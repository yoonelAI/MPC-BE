/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2023 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#pragma once

#include "../BaseSplitter/BaseSplitter.h"
#include "../BaseSplitter/BaseSplitterParserOutputPin.h"
#include "MpegSplitterFile.h"
#include "MpegSplitterSettingsWnd.h"
#include "DSUtil/AudioParser.h"
#include <ITrackInfo.h>
#include <IBDNavSource.h>
#include <deque>
#include <mutex>

#define MpegSplitterName L"MPC MPEG Splitter"
#define MpegSourceName   L"MPC MPEG Source"

class __declspec(uuid("DC257063-045F-4BE2-BD5B-E12279C464F0"))
	CMpegSplitterFilter
	: public CBaseSplitterFilter
	, public IAMStreamSelect
	, public ISpecifyPropertyPages2
	, public IMpegSplitterFilter
	, public CExFilterInfoImpl
{
	REFERENCE_TIME	m_rtStartOffset;
	REFERENCE_TIME	m_rtSeekOffset;
	bool			m_pPipoBimbo;
	CHdmvClipInfo	m_ClipInfo;

	std::unique_ptr<CMpegSplitterFile> m_pFile;
	CComQIPtr<ITrackInfo> m_pTI;

	REFERENCE_TIME m_rtPlaylistDuration;
	REFERENCE_TIME m_rtMin, m_rtMax;

	REFERENCE_TIME m_rtGlobalPCRTimeStamp;

	__int64 m_length;

	BYTE m_MVC_Base_View_R_flag = 0;

	std::map<DWORD, std::unique_ptr<CPacket>> pPackets;

	// BDMenu D-9 (2026-12-08, measurement): the last three audio packets actually handed downstream.
	// A clip change reports them so we can tell whether the old clip's final audio frame was complete
	// (the hole between the two clips measures ~41 ms, about one DTS frame) or was cut short.
	struct D9PktInfo {
		REFERENCE_TIME rtStart = INVALID_TIME;
		REFERENCE_TIME rtStop = INVALID_TIME;
		UINT size = 0;
		BOOL sync = FALSE;
	};
	D9PktInfo m_d9Ring[3];
	int m_d9RingCount = 0;
	std::map<DWORD, bool> m_d9AudioPid;   // cache: is this track an audio pin

	bool m_bIsBD;
	WORD m_tlxCurrentPage = 0;

#ifdef REGISTER_FILTER
	CString m_AudioLanguageOrder, m_SubtitlesLanguageOrder;
#endif
	bool m_ForcedSub, m_SubEmptyPin, m_bSupportMVCExtension;
	int m_AC3CoreOnly;
	CCritSec m_csProps;

	std::deque<std::unique_ptr<CPacket>> m_MVCExtensionQueue;
	std::deque<std::unique_ptr<CPacket>> m_MVCBaseQueue;
	BOOL  m_bUseMVCExtension          = FALSE;
	DWORD m_dwMasterH264TrackNumber   = DWORD_MAX;
	DWORD m_dwMVCExtensionTrackNumber = DWORD_MAX;

	BOOL  m_bHandleDVStream          = FALSE;
	DWORD m_dwMasterDVTrackNumber    = DWORD_MAX;
	DWORD m_dwSecondaryDVTrackNumber = DWORD_MAX;
	std::unique_ptr<CPacket> m_MasterDVStreamPacket;

	std::vector<SyncPoint> m_sps;

	// BDMenu: Blu-ray navigation source
	CComPtr<IBDNavSource> m_pBDNavSource;
	LONG m_nBDNavFlushGen = 0;
	LONG m_nBDNavMarkDone = 0;
	DWORD m_dwBDNavMarkTick = 0;
	void BDNavResync();
	void OnBDNavDelivered(REFERENCE_TIME rtVideo, REFERENCE_TIME rtMax) override { if (m_pBDNavSource) m_pBDNavSource->SetDeliveredTime(rtVideo, rtMax); }
	void OnBDNavLog(LPCWSTR line) override { if (m_pBDNavSource) m_pBDNavSource->Log(line); }
	void OnBDNavTimeShift(REFERENCE_TIME rtDelta) override { if (m_pBDNavSource) m_pBDNavSource->ShiftStreamTime(rtDelta); }
	// BDMenu D-8: called by CBaseSplitterFilter::Stop() right before it waits for the demux thread.
	// The navigation's Read() blocks until data arrives; a BD-J still menu never delivers more, so
	// the demux thread would never answer CMD_EXIT and the player would hang on close.
	void OnStopping() override { if (m_pBDNavSource) m_pBDNavSource->AbortRead(); }
	LONGLONG OnBDNavAvailableBytes() override { return m_pBDNavSource ? m_pBDNavSource->GetAvailableBytes() : -1; }
	int  m_nBDNavLoops = 0;
	// clip changes inside the graph (other audio codec / streams): applied at the clip's first byte
	LONG     m_nBDNavClipDone = 0;
	LONG     m_nBDNavClipArm  = 0;
	bool     m_bBDNavClipCrossed = false;   // the armed boundary was passed (epoch counted), stream change pending
	LONGLONG m_llBDNavClipPos = 0;
	CString  m_strBDNavClip;
	std::recursive_mutex m_mtxBDNavStreams;   // stream lists: demux thread (clip change) vs IAMStreamSelect
	HRESULT  BDNavClipChange(const CString& clipInfo);

	// BDMenu D-12 (2026-12-09): seamless live audio track switch. The audio tracks of a Blu-ray clip are
	// multiplexed with different lead: at the same byte position the PTS of track 0x1101 (Poor Things)
	// runs ~0.27 s ahead of 0x1100 (measured over 68 / 7 jumps: video-audio 0.80 s vs 0.53 s). Renaming
	// the pin at a byte position therefore cut the old track 0.27 s before the new one began -> the
	// renderer padded 320 ms of silence on every manual track change. Now the switch is deferred and
	// made at a time stamp: the new track is parsed and queued while the old one keeps playing until it
	// reaches the new track's first packet (or, if the new track lags, the old one stops and the new one
	// skips forward to it). Demux thread applies it; Enable() only requests it.
	struct BDNavAudioSwitch {
		DWORD from = 0;
		DWORD to   = 0;
		std::vector<CMediaType> mts;
		DWORD tick = 0;                               // request (wall clock)
		int   mode = 0;                               // 0 wait for new, 1 old runs up to new, 2 old stopped, new skips to old
		LONG  epoch = -1;                             // clip the raw time stamps belong to
		REFERENCE_TIME rtOldLast  = INVALID_TIME;     // raw start of the last old-track packet delivered
		REFERENCE_TIME rtNewFirst = INVALID_TIME;     // raw start of the first new-track packet seen
		REFERENCE_TIME rtSwitch   = INVALID_TIME;     // raw switch time
		int   nOldAfter   = 0;                        // old-track packets delivered after the new one appeared
		int   nNewSkipped = 0;                        // new-track packets dropped (before the switch time)
		std::deque<std::unique_ptr<CPacket>> queue;   // new-track packets waiting for the switch
		LPCWSTR reason = nullptr;                     // why the switch was decided (log text)
	};
	CCritSec m_csBDNavSwitch;                         // m_pBDNavSwitch: Enable() (UI) vs demux thread
	std::unique_ptr<BDNavAudioSwitch> m_pBDNavSwitch;
	// BDMenu D-12 fix (2026-12-09): a switch that is decided but not yet executed. It must NOT be
	// applied from inside DeliverPacket(): HandleMPEGPacket() holds a reference to pPackets[TrackNumber]
	// across that call and BDNavApplyAudioSwitch() erases pPackets[s->from] -- when the triggering
	// packet belongs to the old track (the "old track reached the new one" case) that reference is the
	// entry being freed, and the following p.reset(DNew CPacket()) writes into released memory
	// (confirmed with full page heap: c0000005 at HandleMPEGPacket+0xa1, mov r12,[rdi]).
	std::unique_ptr<BDNavAudioSwitch> m_pBDNavSwitchReady;   // decided, waiting for the demux loop
	volatile DWORD m_dwBDNavSwitchTo = DWORD_MAX;     // lock-free hint for the demux loop / Info()
	void BDNavRequestAudioSwitch(DWORD from, DWORD to, const std::vector<CMediaType>& mts);
	bool BDNavAudioSwitchPacket(std::unique_ptr<CPacket>& p);   // true = packet consumed
	void BDNavApplyAudioSwitch(std::unique_ptr<BDNavAudioSwitch> s, LPCWSTR reason, bool bDeliverQueue);
	void BDNavApplyReadyAudioSwitch();                // demux loop only: no pPackets reference alive
	void BDNavCommitPendingAudioSwitch(LPCWSTR reason, bool bDeliverQueue);

	// BDMenu P-1 (audio gap fill, 2026-12-06): a clip with no audio at all (e.g. the 15.6 s silent
	// intro of Once a Thief) leaves the audio track with a hole in its time line. The audio renderer
	// then sees a sample that is far ahead of its clock and jumps the reference clock forward by the
	// hole's length -- the whole intro is re-timed as "late" and played at ~7x speed ("flashes by").
	// Confirmed with logs: stream time 1.367 s -> 17.053 s within 84 ms, audio gap 15.633 s.
	// Fix: while the demuxer is inside such a clip, keep the audio pin fed with silence whose time
	// stamps continue right where the audio track stopped, so its clock advances normally and the
	// next real sample is contiguous instead of a 15.6 s jump.
	bool           m_bBDNavSilenceFill   = false;   // currently filling
	DWORD          m_dwBDNavSilencePid   = 0;       // audio pin being fed
	DWORD          m_dwBDNavGapTick      = 0;       // wall clock when the audio/video clip gap was first seen
	REFERENCE_TIME m_rtBDNavSilenceNext  = INVALID_TIME; // stream time of the next silence packet
	REFERENCE_TIME m_rtBDNavSilenceFrom  = INVALID_TIME; // where this activation started (for the F1 log)
	bool           m_bBDNavFillLimitLogged = false;      // one "silence fill bound" line per activation
	CMediaType     m_mtBDNavAudioOrig;              // audio media type before the fill (restored on exit)
	bool           m_bBDNavAudioOrigValid = false;
	int            m_nBDNavSilenceLogs     = 0;
	void BDNavFillAudioSilence();
	void BDNavStopAudioSilence(bool bRestoreType, REFERENCE_TIME rtReal = INVALID_TIME);
	void OnBDNavAudioPacket(DWORD pid, REFERENCE_TIME rt) override;

	HRESULT CreateOutputs(IAsyncReader* pAsyncReader);
	void	ReadClipInfo(LPCOLESTR pszFileName);

	STDMETHODIMP GetDuration(LONGLONG* pDuration);

	bool DemuxInit();
	void DemuxSeek(REFERENCE_TIME rt);
	bool DemuxLoop();
	bool BuildPlaylist(LPCWSTR pszFileName, CHdmvClipInfo::CPlaylist& files, BOOL bReadMVCExtension = TRUE);
	bool BuildChapters(LPCWSTR pszFileName, CHdmvClipInfo::CPlaylist& PlaylistItems, CHdmvClipInfo::CPlaylistChapter& Items);

	HRESULT DeliverPacket(std::unique_ptr<CPacket> p);

	template<typename T>
	HRESULT HandleMPEGPacket(const DWORD TrackNumber, const __int64 nBytes, const T& h, const REFERENCE_TIME rtStartOffset, const BOOL bStreamUsePTS, const UINT32 Flag = 0);
	HRESULT DemuxNextPacket(const REFERENCE_TIME rtStartOffset);

	void HandleStream(CMpegSplitterFile::stream& s, CString fName, DWORD dwPictAspectRatioX, DWORD dwPictAspectRatioY, CStringA& palette);

	CString FormatStreamName(const CMpegSplitterFile::stream& s, const CMpegSplitterFile::stream_type type);

	__int64 SeekBD(const REFERENCE_TIME rt);

public:
	CMpegSplitterFilter(LPUNKNOWN pUnk, HRESULT* phr, const CLSID& clsid = __uuidof(CMpegSplitterFilter));
	void SetPipo(bool bPipo) {
		m_pPipoBimbo = bPipo;
	};

	void GetMediaTypes(CMpegSplitterFile::stream_type sType, std::vector<CMediaType>& mts);

	bool m_hasHdmvDvbSubPin;
	bool IsHdmvDvbSubPinDrying();

	DECLARE_IUNKNOWN
	STDMETHODIMP NonDelegatingQueryInterface(REFIID riid, void** ppv);
	STDMETHODIMP GetClassID(CLSID* pClsID);
	STDMETHODIMP Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt);

	// CBaseFilter

	STDMETHODIMP QueryFilterInfo(FILTER_INFO* pInfo);

	// IAMStreamSelect

	STDMETHODIMP Count(DWORD* pcStreams);
	STDMETHODIMP Enable(long lIndex, DWORD dwFlags);
	STDMETHODIMP Info(long lIndex, AM_MEDIA_TYPE** ppmt, DWORD* pdwFlags, LCID* plcid, DWORD* pdwGroup, WCHAR** ppszName, IUnknown** ppObject, IUnknown** ppUnk);

	// ISpecifyPropertyPages2

	STDMETHODIMP GetPages(CAUUID* pPages);
	STDMETHODIMP CreatePage(const GUID& guid, IPropertyPage** ppPage);

	// IMpegSplitterFilter
	STDMETHODIMP Apply();

#ifdef REGISTER_FILTER
	STDMETHODIMP SetAudioLanguageOrder(WCHAR *nValue);
	STDMETHODIMP_(WCHAR *) GetAudioLanguageOrder();

	STDMETHODIMP SetSubtitlesLanguageOrder(WCHAR *nValue);
	STDMETHODIMP_(WCHAR *) GetSubtitlesLanguageOrder();
#endif

	STDMETHODIMP SetForcedSub(BOOL nValue);
	STDMETHODIMP_(BOOL) GetForcedSub();

	STDMETHODIMP SetTrueHD(int nValue);
	STDMETHODIMP_(int) GetTrueHD();

	STDMETHODIMP SetSubEmptyPin(BOOL nValue);
	STDMETHODIMP_(BOOL) GetSubEmptyPin();

	STDMETHODIMP SetSupportMVCExtension(BOOL nValue);
	STDMETHODIMP_(BOOL) GetSupportMVCExtension();

	// IKeyFrameInfo
	STDMETHODIMP_(HRESULT) GetKeyFrameCount(UINT& nKFs);
	STDMETHODIMP_(HRESULT) GetKeyFrames(const GUID* pFormat, REFERENCE_TIME* pKFs, UINT& nKFs);

	// IExFilterInfo
	STDMETHODIMP GetPropertyInt(LPCSTR field, int* value) override;
};

class __declspec(uuid("1365BE7A-C86A-473C-9A41-C0A6E82C9FA3"))
	CMpegSourceFilter : public CMpegSplitterFilter
{
public:
	CMpegSourceFilter(LPUNKNOWN pUnk, HRESULT* phr, const CLSID& clsid = __uuidof(CMpegSourceFilter));
};

class CMpegSplitterOutputPin
	: public CBaseSplitterParserOutputPin
	, public CSubtitleStatus
{
	CMpegSplitterFile::stream_type m_type;
public:
	CMpegSplitterOutputPin(std::vector<CMediaType>& mts, CMpegSplitterFile::stream_type type, LPCWSTR pName, CBaseFilter* pFilter, CCritSec* pLock, HRESULT* phr);

	HRESULT CheckMediaType(const CMediaType* pmt);
	HRESULT DeliverNewSegment(REFERENCE_TIME tStart, REFERENCE_TIME tStop, double dRate);
	HRESULT QueuePacket(std::unique_ptr<CPacket> p);

	STDMETHODIMP Connect(IPin* pReceivePin, const AM_MEDIA_TYPE* pmt);
};
