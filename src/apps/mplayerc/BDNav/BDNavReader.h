/*
 * BDNavReader.h - DirectShow source filter feeding the libbluray navigation stream (MPEG-TS)
 * into MPC-BE's MPEG splitter. Modelled on MPC Stream Reader (CUDPReader / CLiveStream).
 * License: GPLv3 (same as MPC-BE)
 */

#pragma once

#include <deque>
#include <ExtLib/AsyncReader/asyncio.h>
#include <ExtLib/AsyncReader/asyncrdr.h>
#include <IBDNavSource.h>

#define BDNavReaderName L"MPC BD Navigation Source"

class CBDNavReader;

class CBDNavStream
	: public CAsyncStream
	, public CAMThread
{
	struct CPacket {
		std::unique_ptr<BYTE[]> m_buff;
		ULONGLONG m_start, m_end;
		CPacket(const BYTE* p, ULONGLONG start, UINT size);
	};

	CCritSec            m_csLock;
	CCritSec            m_csPacketsLock;
	std::deque<CPacket> m_packets;

	DWORD               m_RequestCmd = 0;
	ULONGLONG           m_pos = 0;
	ULONGLONG           m_len = 0;
	// BDMenu P5 -> P6 prep (2026-12-05, mpv-style shallow read-ahead, first slice): wall-clock time this
	// read segment started, set in Start(). Stands in for "where normal 1x playback should be" during
	// the window before the splitter/graph exists and BDNAV_MAXAHEAD below has no delivered-time value
	// to compare against (see ThreadProc()).
	DWORD               m_dwSegmentStartTick = 0;
	CAMEvent            m_EventComplete;
	volatile ULONGLONG  m_SizeComplete = 0;
	volatile BOOL       m_bEndOfStream = FALSE;
	volatile BOOL       m_bSegmentEnd = FALSE;   // format change: no more data for this graph
	volatile BOOL       m_bAbort = FALSE;        // BDMenu D-8: the splitter is stopping -> leave Read()
	volatile BOOL       m_bDrainedPosted = FALSE;
	volatile LONGLONG   m_rtDelivered = -1;      // latest video stop time (read-ahead limit)
	volatile LONGLONG   m_rtDeliveredMax = -1;   // latest stop time of any stream
	volatile LONG       m_bAheadLogged = 0;
public:
	volatile BOOL       m_bDetecting = FALSE;   // splitter scans for streams: no read-ahead limits
private:

	volatile LONG       m_flushGen = 0;
	volatile LONGLONG   m_flushPos = 0;

	struct CMarker {
		LONG      id;
		ULONGLONG pos;
		uint64_t  title90k, dur90k;
		int       playlist;
		uint32_t  seq;
		uint32_t  flags;
	};
	CCritSec            m_csMarkers;
	std::deque<CMarker> m_markers;
	LONG                m_nextMarkerId = 1;

	struct CClipChange {
		LONG      id;
		ULONGLONG pos;
		CString   clipInfo;
	};
	std::deque<CClipChange> m_clips;   // under m_csMarkers
	LONG                m_nextClipId = 1;

	void Append(const BYTE* buff, UINT len);
	ULONGLONG GetPacketsSize();
	ULONGLONG GetUnreadSize();
	void CheckBuffer();
	void EmptyBuffer();
	void TruncateUnread();

	DWORD ThreadProc() override;

public:
	enum CMD {
		CMD_INIT,
		CMD_RUN,
		CMD_STOP,
		CMD_EXIT
	};

	CBDNavReader*       m_pOwner = nullptr;   // for the stream time (read-ahead limit)

	CBDNavStream() = default;
	virtual ~CBDNavStream();

	bool Start();
	void Clear();
	// BDMenu D-8: called from the splitter's Stop() before it waits for the demux thread. Makes a
	// pending Read() return E_FAIL instead of waiting for data that may never come (BD-J still menu).
	void AbortRead() { m_bAbort = TRUE; m_EventComplete.Set(); }
	void ClearAbort() { m_bAbort = FALSE; }   // BDMenu H6, see CBDNavReader::Stop()
	// diagnostics: public accessor for the private GetUnreadSize() below (same value the reader thread
	// itself throttles on).
	ULONGLONG GetUnreadSizeNow() { return GetUnreadSize(); }

	// CAsyncStream
	HRESULT SetPointer(LONGLONG llPos) override;
	HRESULT Read(PBYTE pbBuffer, DWORD dwBytesToRead, BOOL bAlign, LPDWORD pdwBytesRead) override;
	LONGLONG Size(LONGLONG* pSizeAvailable) override;

	LONG GetFlushGeneration(LONGLONG* pPos) { if (pPos) *pPos = m_flushPos; return m_flushGen; }
	HRESULT GetNextMarker(LONG afterId, LONG* pId, LONGLONG* pPos);
	HRESULT SetMarkerTime(LONG id, REFERENCE_TIME rt);
	HRESULT GetNextClipChange(LONG afterId, LONG* pId, LONGLONG* pPos, LPWSTR pszClipInfo, int cch);
	LONGLONG GetLength() { CAutoLock cPacketLock(&m_csPacketsLock); return (LONGLONG)m_len; }
	void SetDelivered(REFERENCE_TIME rtVideo, REFERENCE_TIME rtMax);
	// end of the delivered data (played-out check): latest stop time, at most 1 s after the latest video
	REFERENCE_TIME GetDelivered() const;
	REFERENCE_TIME GetDeliveredVideo() const { return m_rtDelivered >= 0 ? m_rtDelivered : m_rtDeliveredMax; }
	bool IsDrained() const { return !!m_bDrainedPosted; }
	DWORD Alignment() override;
	void Lock() override;
	void Unlock() override;
};

class __declspec(uuid("6B1C2A51-8E1F-4C55-9D2B-BD0A7E11C0DE"))
	CBDNavReader
	: public CAsyncReader
	, public IFileSourceFilter
	, public IBDNavSource
{
	CBDNavStream m_stream;
	CStringW     m_fn;
	REFERENCE_TIME m_rtLastStreamTime = 0;
	volatile LONG  m_nLogBudget = 400;

public:
	CBDNavReader(IUnknown* pUnk, HRESULT* phr);
	~CBDNavReader();

	REFERENCE_TIME GetStreamTimeNow();
	bool IsRunningNow() const { return m_State == State_Running; }
	// diagnostics: delivered (demuxed) video stop time, same value the read-ahead throttle itself
	// compares against GetStreamTimeNow() -- lets a log line show whether delivery is advancing
	// (buffer still healthy) or stuck (the renderer is actually starved) during a slow-read window.
	REFERENCE_TIME GetDeliveredVideoNow() { return m_stream.GetDeliveredVideo(); }
	// diagnostics: bytes of TS data read from the disc but not yet handed to the splitter -- the
	// pipeline's own slack. Near zero at the same moment frames stop advancing points at "fed too
	// close to the edge, no margin for a scheduling blip" rather than "the disc itself went slow".
	ULONGLONG GetUnreadBytesNow() { return m_stream.GetUnreadSizeNow(); }

	DECLARE_IUNKNOWN
	STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void** ppv);

	// CBaseFilter
	STDMETHODIMP QueryFilterInfo(FILTER_INFO* pInfo);
	STDMETHODIMP Stop();
	STDMETHODIMP Pause();
	STDMETHODIMP Run(REFERENCE_TIME tStart);

	// IFileSourceFilter
	STDMETHODIMP Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt);
	STDMETHODIMP GetCurFile(LPOLESTR* ppszFileName, AM_MEDIA_TYPE* pmt);

	// IBDNavSource
	STDMETHODIMP_(LONG) GetFlushGeneration(LONGLONG* pFlushPos) { return m_stream.GetFlushGeneration(pFlushPos); }
	STDMETHODIMP GetNextMarker(LONG afterId, LONG* pId, LONGLONG* pPos) { return m_stream.GetNextMarker(afterId, pId, pPos); }
	STDMETHODIMP SetMarkerTime(LONG id, REFERENCE_TIME rt) { return m_stream.SetMarkerTime(id, rt); }
	STDMETHODIMP SetDeliveredTime(REFERENCE_TIME rtVideo, REFERENCE_TIME rtMax) { m_stream.SetDelivered(rtVideo, rtMax); return S_OK; }
	STDMETHODIMP Log(LPCWSTR line);
	STDMETHODIMP GetNextClipChange(LONG afterId, LONG* pId, LONGLONG* pPos, LPWSTR pszClipInfo, int cch) { return m_stream.GetNextClipChange(afterId, pId, pPos, pszClipInfo, cch); }
	STDMETHODIMP ClipChangeDone(LONG id, HRESULT hr);
	STDMETHODIMP_(LONGLONG) GetAvailableBytes() { return m_stream.GetLength(); }
	STDMETHODIMP SetDetecting(BOOL bDetecting) { m_stream.m_bDetecting = bDetecting; return S_OK; }
	STDMETHODIMP ShiftStreamTime(REFERENCE_TIME rtDelta);
	STDMETHODIMP AbortRead() { m_stream.AbortRead(); return S_OK; }

	// graph segment played out: all data read and the stream time passed the last delivered sample
	bool IsPlayedOut();
	// ms of delivered data not yet played, -1 = unknown
	int  RemainingMs();
};
