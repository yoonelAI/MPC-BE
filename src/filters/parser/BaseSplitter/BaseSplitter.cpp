/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2024 see Authors.txt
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

#include "stdafx.h"
#include <moreuuids.h>
#include "DSUtil/std_helper.h"
#include "Version.h"
#include "BaseSplitter.h"

//
// CBaseSplitterFilter
//

CBaseSplitterFilter::CBaseSplitterFilter(LPCWSTR pName, LPUNKNOWN pUnk, HRESULT* phr, const CLSID& clsid)
	: CBaseFilter(pName, pUnk, this, clsid)
{
	if (phr) {
		*phr = S_OK;
	}

	m_pInput.reset(DNew CBaseSplitterInputPin(L"CBaseSplitterInputPin", this, this, phr));
}

CBaseSplitterFilter::~CBaseSplitterFilter()
{
	CAutoLock cAutoLock(this);

	CAMThread::CallWorker(CMD_EXIT);
	CAMThread::Close();
}

bool CBaseSplitterFilter::IsSomePinDrying()
{
	for (const auto pPin: m_pActivePins) {
		if (!pPin->IsDiscontinuous() && pPin->QueueCount() == 0) {
			return true;
		}
	}

	return false;
}

STDMETHODIMP CBaseSplitterFilter::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	CheckPointer(ppv, E_POINTER);

	*ppv = nullptr;

	if (m_pInput && riid == __uuidof(IFileSourceFilter)) {
		return E_NOINTERFACE;
	}

	return
		QI(IFileSourceFilter)
		QI(IMediaSeeking)
		QI(IAMOpenProgress)
		QI2(IAMMediaContent)
		QI2(IAMExtendedSeeking)
		QI(IKeyFrameInfo)
		QI(IBufferInfo)
		QI(IExFilterConfig)
		QI(IPropertyBag)
		QI(IPropertyBag2)
		QI(IDSMPropertyBag)
		QI(IDSMResourceBag)
		QI(IDSMChapterBag)
		__super::NonDelegatingQueryInterface(riid, ppv);
}

CBaseSplitterOutputPin* CBaseSplitterFilter::GetOutputPin(DWORD TrackNum)
{
	CAutoLock cAutoLock(&m_csPinMap);

	auto it = m_pPinMap.find(TrackNum);
	if (it != m_pPinMap.end()) {
		return (*it).second;
	}

	return nullptr;
}

DWORD CBaseSplitterFilter::GetOutputTrackNum(CBaseSplitterOutputPin* pPin)
{
	CAutoLock cAutoLock(&m_csPinMap);

	for (const auto& [TrackNum, pPinTmp] : m_pPinMap) {
		if (pPinTmp == pPin) {
			return TrackNum;
		}
	}

	return (DWORD)-1;
}

HRESULT CBaseSplitterFilter::RenameOutputPin(DWORD TrackNumSrc, DWORD TrackNumDst, std::vector<CMediaType> mts, BOOL bNeedReconnect /*= FALSE*/)
{
	CAutoLock cAutoLock(&m_csPinMap);

	auto it = m_pPinMap.find(TrackNumSrc);
	if (it != m_pPinMap.end()) {
		CBaseSplitterOutputPin* pPin = (*it).second;
		AM_MEDIA_TYPE* pmt = nullptr;
		HRESULT hr = S_OK;

		if (CComQIPtr<IPin> pPinTo = pPin->GetConnected()) {
			for (size_t i = 0; i < mts.size(); i++) {
				if (S_OK == pPinTo->QueryAccept(&mts[i])) {
					pmt = &mts[i];
					break;
				}
			}

			if (!pmt) {
				pmt = &mts[0];
			}

			if (bNeedReconnect) {
				hr = ReconnectPin(pPinTo, pmt);
			}
		}

		m_pPinMap.erase(it);
		m_pPinMap[TrackNumDst] = pPin;

		if (pmt) {
			CAutoLock cAutoLock(&m_csmtnew);
			m_mtnew[TrackNumDst] = *pmt;
		}

		return hr;
	}

	return E_FAIL;
}

HRESULT CBaseSplitterFilter::AddOutputPin(DWORD TrackNum, std::unique_ptr<CBaseSplitterOutputPin>& pPin)
{
	CAutoLock cAutoLock(&m_csPinMap);

	if (!pPin) {
		return E_INVALIDARG;
	}
	m_pPinMap[TrackNum] = pPin.get();
	m_pOutputs.emplace_back(std::move(pPin));
	return S_OK;
}

HRESULT CBaseSplitterFilter::DeleteOutputs()
{
	m_rtDuration = 0;

	m_pRetiredOutputs.clear();

	CAutoLock cAutoLockF(this);
	if (m_State != State_Stopped) {
		return VFW_E_NOT_STOPPED;
	}

	while (m_pOutputs.size()) {
		std::unique_ptr<CBaseSplitterOutputPin> pPin = std::move(m_pOutputs.front());
		m_pOutputs.pop_front();

		if (IPin* pPinTo = pPin->GetConnected()) {
			pPinTo->Disconnect();
		}
		pPin->Disconnect();
		// we can't just let it be deleted now, something might have AddRefed on it (graphedit...)
		m_pRetiredOutputs.emplace_back(std::move(pPin));
	}

	CAutoLock cAutoLockPM(&m_csPinMap);
	m_pPinMap.clear();

	CAutoLock cAutoLockMT(&m_csmtnew);
	m_mtnew.clear();

	DelAllProperties();
	ResRemoveAll();
	ChapRemoveAll();

	m_fontinst.UninstallFonts();

	m_pSyncReader.Release();

	return S_OK;
}

void CBaseSplitterFilter::DeliverBeginFlush()
{
	m_fFlushing = true;
	for (auto& pPin : m_pOutputs) {
		pPin->DeliverBeginFlush();
	}
}

void CBaseSplitterFilter::DeliverEndFlush()
{
	for (auto& pPin : m_pOutputs) {
		pPin->DeliverEndFlush();
	}
	m_fFlushing = false;
	m_eEndFlush.Set();
}

DWORD CBaseSplitterFilter::ThreadProc()
{
	if (m_pSyncReader) {
		m_pSyncReader->SetBreakEvent(GetRequestHandle());
	}

	if (!DemuxInit()) {
		for (;;) {
			DWORD cmd = GetRequest();
			if (cmd == CMD_EXIT) {
				CAMThread::m_hThread = nullptr;
			}
			Reply(S_OK);
			if (cmd == CMD_EXIT) {
				return 0;
			}
		}
	}

	m_eEndFlush.Set();
	m_fFlushing = false;

	for (DWORD cmd = (DWORD)-1; ; cmd = GetRequest()) {
		if (cmd == CMD_EXIT) {
			m_hThread = nullptr;
			Reply(S_OK);
			return 0;
		}

		SetThreadPriority(m_hThread, m_priority);

		m_rtStart = m_rtNewStart;
		m_rtStop = m_rtNewStop;

		DemuxSeek(m_rtStart);

		if (cmd != (DWORD)-1) {
			Reply(S_OK);
		}

		m_eEndFlush.Wait();

		m_pActivePins.clear();

		for(auto& pPin : m_pOutputs) {
			if (m_fFlushing) {
				break;
			}
			if (pPin->IsConnected() && pPin->IsActive()) {
				m_pActivePins.push_back(pPin.get());
				pPin->DeliverNewSegment(m_rtStart, m_rtStop, m_dRate);
			}
		}

		m_rtOffset = INVALID_TIME;

		do {
			m_bDiscontinuitySent.clear();
		} while (!DemuxLoop());

		for (const auto pPin : m_pActivePins) {
			if (CheckRequest(&cmd)) {
				break;
			}
			pPin->QueueEndOfStream();
		}
	}

	ASSERT(0); // we should only exit via CMD_EXIT

	m_hThread = nullptr;
	return 0;
}

void CBaseSplitterFilter::BDNavTimePacket(CPacket* p, CBaseSplitterOutputPin* pPin)
{
	// BDMenu, demux thread, p->rtStart valid
	constexpr REFERENCE_TIME kFrame = 417083; // one 23.976 fps frame: gap after the previous clip's last picture
	const REFERENCE_TIME raw = p->rtStart;
	const LONG seq = p->nBDNavEpoch;

	LONGLONG resync = InterlockedExchange64(&m_rtResyncTo, INVALID_TIME);
	if (m_bBDNavRestart) {
		// the graph was stopped / seeked: its stream time restarts at 0 -> so does the data
		m_bBDNavRestart = false;
		resync = INVALID_TIME;
		REFERENCE_TIME oldOff = INVALID_TIME;
		const auto itOld = m_BDNavEpochOff.find(seq);
		if (itOld != m_BDNavEpochOff.end()) {
			oldOff = itOld->second;
		} else if (!m_BDNavEpochOff.empty()) {
			oldOff = m_BDNavEpochOff.rbegin()->second;
		}
		m_BDNavEpochOff.clear();
		// diagnostics: the jump-trace baseline is tied to the old position too -- a stale value here
		// would misreport the position change itself as a "jump" on every track, including non-subtitle ones
		m_BDNavTrackLastRT.clear();
		m_BDNavEpochOff[seq] = -raw;
		m_rtBDNavAVEnd = INVALID_TIME;
		m_rtBDNavLastOut = INVALID_TIME;
		m_rtBDNavLastVideo = INVALID_TIME;
		m_rtBDNavVideoEnd = INVALID_TIME;
		m_rtBDNavAudioEnd = INVALID_TIME;
		m_rtBDNavBoundaryEnd = INVALID_TIME;
		if (oldOff != INVALID_TIME) {
			const REFERENCE_TIME delta = -raw - oldOff;
			CString m;
			m.Format(L"splitter: graph restarted (stop / seek): stream times move by %.3f s", delta / 1e7);
			OnBDNavLog(m);
			OnBDNavTimeShift(delta);
		}
	}
	if (resync != INVALID_TIME) {
		// user jump (flushed): the new data continues at the current stream time
		m_BDNavEpochOff.clear();
		m_BDNavTrackLastRT.clear();   // same reason: old time stamps are from before the jump
		m_BDNavEpochOff[seq] = resync - raw;
		m_rtBDNavAVEnd = INVALID_TIME;
		m_rtBDNavVideoEnd = INVALID_TIME;
		m_rtBDNavAudioEnd = INVALID_TIME;
		m_rtBDNavBoundaryEnd = INVALID_TIME;
	}

	REFERENCE_TIME off;
	const auto it = m_BDNavEpochOff.find(seq);
	if (it != m_BDNavEpochOff.end()) {
		off = it->second;
	} else if (!m_BDNavEpochOff.empty() && seq < m_BDNavEpochOff.begin()->first) {
		off = m_BDNavEpochOff.begin()->second;   // late packet of a clip before the resync
	} else {
		if (m_rtBDNavAVEnd == INVALID_TIME) {
			// first timed packet of the graph starts at stream time 0 (the clips' own time stamps can start
			// anywhere, e.g. 600 s: the renderer would wait that long)
			off = m_BDNavEpochOff.empty() ? -raw : m_BDNavEpochOff.rbegin()->second;
		} else {
			// next clip / disc seek: right after BOTH tracks have ended (m_rtBDNavBoundaryEnd).
			// The old rule added one frame to the latest packet START -- right for the picture, wrong
			// for the audio: that single frame was the audible hole (D-9, 41.7 ms on Poor Things).
			const REFERENCE_TIME rtOldStart = m_rtBDNavAVEnd + kFrame;
			const REFERENCE_TIME rtBoundary = (m_rtBDNavBoundaryEnd != INVALID_TIME) ? m_rtBDNavBoundaryEnd : rtOldStart;
			off = rtBoundary - raw;
			CString m;
			m.Format(L"splitter: clip %ld starts on track %u, time stamps from %.3f s, continues at %.3f s",
				seq, p->TrackNumber, raw / 1e7, (raw + off) / 1e7);
			OnBDNavLog(m);

			// BDMenu D-9 fix (2026-12-09): the numbers behind the choice, kept for verification.
			// "gap was" is what the old rule left, "gap now" is what remains -- Poor Things clip 5
			// should read 41.7 ms -> 6.2 ms.
			if (m_rtBDNavVideoEnd != INVALID_TIME || m_rtBDNavAudioEnd != INVALID_TIME) {
				const REFERENCE_TIME ve = m_rtBDNavVideoEnd;
				const REFERENCE_TIME ae = m_rtBDNavAudioEnd;
				const REFERENCE_TIME ref = (ae != INVALID_TIME) ? ae : ve;
				CString mb;
				mb.Format(L"splitter: clip %ld boundary: video end %.3f s, audio end %.3f s, start %.3f s (was %.3f s) | audio gap was %+.1f ms, now %+.1f ms",
					seq,
					(ve == INVALID_TIME) ? -1.0 : ve / 1e7,
					(ae == INVALID_TIME) ? -1.0 : ae / 1e7,
					rtBoundary / 1e7,
					rtOldStart / 1e7,
					(double)(rtOldStart - ref) / 10000.0,
					(double)(rtBoundary - ref) / 10000.0);
				OnBDNavLog(mb);
			}
		}
		m_BDNavEpochOff[seq] = off;
		while (m_BDNavEpochOff.size() > 8) {
			m_BDNavEpochOff.erase(m_BDNavEpochOff.begin());
		}
	}
	p->rtStart += off;
	p->rtStop  += off;

	{
		// diagnostics: a track enters another clip (epoch)
		auto ts = m_BDNavTrackSeq.find(p->TrackNumber);
		if ((ts == m_BDNavTrackSeq.end() || ts->second != seq) && m_nBDNavTraceBudget > 0) {
			m_nBDNavTraceBudget--;
			CString m;
			m.Format(L"splitter: track %u in clip %ld: raw %.3f -> %.3f s (offset %.3f, a/v end %.3f)",
				p->TrackNumber, seq, raw / 1e7, p->rtStart / 1e7, off / 1e7, m_rtBDNavAVEnd == INVALID_TIME ? -1.0 : m_rtBDNavAVEnd / 1e7);
			OnBDNavLog(m);
		}
		m_BDNavTrackSeq[p->TrackNumber] = seq;
	}

	{
		// diagnostics (subtitle lengthening investigation): does this track's own time stamp move
		// backward, or jump unusually far forward, right after a clip change? A disc read stall during
		// the boundary could leave one track (suspect: PG/subtitle, delivered independently of the
		// video/audio pacing that sets the shared offset) delayed relative to the others, so the
		// player could briefly be asked to show two overlapping or oddly-spaced subtitle frames.
		// Logging only: does not change what is delivered or how.
		const auto itLast = m_BDNavTrackLastRT.find(p->TrackNumber);
		const bool bSub = pPin->CurrentMediaType().majortype == MEDIATYPE_Subtitle;
		if (itLast != m_BDNavTrackLastRT.end() && m_nBDNavGapTraceBudget > 0) {
			const REFERENCE_TIME delta = p->rtStart - itLast->second;
			// 1 s backward, or > 4 s forward in one packet: not normal frame-to-frame spacing
			if (delta < -10000000LL || delta > 40000000LL) {
				m_nBDNavGapTraceBudget--;
				const LONGLONG avail = OnBDNavAvailableBytes();
				CString mb;
				if (avail >= 0) {
					mb.Format(L", read %.1f MB", avail / 1048576.0);
				}
				CString m;
				m.Format(L"splitter: track %u%s time stamp jump at clip %ld: %.3f s -> %.3f s (delta %.3f s)%s",
					p->TrackNumber, bSub ? L" (subtitle)" : L"", seq, itLast->second / 1e7, p->rtStart / 1e7, delta / 1e7, mb.GetString());
				OnBDNavLog(m);
			}
		}
		// diagnostics: a periodic (not threshold-triggered) subtitle-lag sample -- how far this
		// track's own last time stamp trails the audio/video read-ahead right now -- captured once
		// every ~2 s per track so the log shows the lag building up (or not) before any jump fires.
		if (bSub && m_rtBDNavAVEnd != INVALID_TIME && m_nBDNavLagTraceBudget > 0) {
			const DWORD now = ::GetTickCount();
			if (!m_dwBDNavLagLogTick || now - m_dwBDNavLagLogTick >= 2000) {
				m_dwBDNavLagLogTick = now;
				m_nBDNavLagTraceBudget--;
				const REFERENCE_TIME lag = m_rtBDNavAVEnd - p->rtStart;   // positive = subtitle behind A/V
				const LONGLONG avail = OnBDNavAvailableBytes();
				CString mb;
				if (avail >= 0) {
					mb.Format(L", read %.1f MB", avail / 1048576.0);
				}
				CString m;
				m.Format(L"splitter: subtitle track %u lag vs A/V: %.3f s (subtitle at %.3f s, A/V at %.3f s)%s",
					p->TrackNumber, lag / 1e7, p->rtStart / 1e7, m_rtBDNavAVEnd / 1e7, mb.GetString());
				OnBDNavLog(m);
			}
		}
		m_BDNavTrackLastRT[p->TrackNumber] = p->rtStart;
	}

	// time marker: the first timed packet after it
	if (m_nBDNavMarkArm) {
		InterlockedCompareExchange64(&m_rtBDNavMarkTime, p->rtStart, INVALID_TIME);
	}

	// read-ahead limit / played-out check: what was demuxed (includes the output queues)
	const CMediaType& mt = pPin->CurrentMediaType();
	const bool bVideo = mt.majortype == MEDIATYPE_Video && mt.subtype != MEDIASUBTYPE_DVD_SUBPICTURE;
	if (bVideo) {
		m_rtBDNavLastVideo = p->rtStart;
	}
	if (bVideo || mt.majortype == MEDIATYPE_Audio) {
		if (m_rtBDNavAVEnd == INVALID_TIME || p->rtStart > m_rtBDNavAVEnd) {
			m_rtBDNavAVEnd = p->rtStart;
		}
		// BDMenu D-9 fix (2026-12-09): keep each track's own end point, then take the later one as the
		// place where the next clip starts. A single "latest packet start" value cannot express this:
		// adding one frame to it is right for the picture but wrong for the audio, which is exactly
		// what left the 41.7 ms hole at Poor Things clip 5.
		if (bVideo) {
			const REFERENCE_TIME ve = p->rtStart + kFrame;
			if (m_rtBDNavVideoEnd == INVALID_TIME || ve > m_rtBDNavVideoEnd) {
				m_rtBDNavVideoEnd = ve;
			}
		} else {
			const REFERENCE_TIME ae = (p->rtStop > p->rtStart) ? p->rtStop : p->rtStart;
			if (m_rtBDNavAudioEnd == INVALID_TIME || ae > m_rtBDNavAudioEnd) {
				m_rtBDNavAudioEnd = ae;
			}
		}
		{
			const REFERENCE_TIME ve = m_rtBDNavVideoEnd;
			const REFERENCE_TIME ae = m_rtBDNavAudioEnd;
			REFERENCE_TIME be = (ve != INVALID_TIME) ? ve : ae;
			if (ae != INVALID_TIME && (be == INVALID_TIME || ae > be)) {
				be = ae;
			}
			m_rtBDNavBoundaryEnd = be;
		}
		// BDMenu P-1: a real audio packet arrived -- let the filter stop injecting silence and
		// restore the audio pin's media type before this packet is delivered (m_mtnew is applied
		// further down in DeliverPacket()).
		if (!bVideo) {
			OnBDNavAudioPacket(p->TrackNumber, p->rtStart);
		}
	}
	if (m_rtBDNavLastOut == INVALID_TIME || p->rtStart > m_rtBDNavLastOut) {
		m_rtBDNavLastOut = p->rtStart;
	}
	OnBDNavDelivered(m_rtBDNavLastVideo, m_rtBDNavLastOut);
}

HRESULT CBaseSplitterFilter::DeliverPacket(std::unique_ptr<CPacket> p)
{
	HRESULT hr = S_FALSE;

	CBaseSplitterOutputPin* pPin = GetOutputPin(p->TrackNumber);
	if (!pPin || !pPin->IsConnected() || !Contains(m_pActivePins, pPin)) {
		return S_FALSE;
	}

	if (p->rtStart != INVALID_TIME) {
		// BDMenu F1-followup (2026-12-07): synthetic silence must NOT become the reported position.
		// m_rtCurrent feeds GetPositions() and get_CurrentMarker(), so letting a fill run to 16.5 s
		// pushed the seek bar straight to the end of the intro (twice: once per activation, 16.512 s
		// and 18.161 s) and left it frozen there afterwards. Silence is not content -- only real
		// packets may move the reported position. Nothing else reads m_rtCurrent (it is not the
		// read anchor), so this changes reporting only.
		if (!p->bBDNavSilence) {
			m_rtCurrent = p->rtStart;
		}

		// BDMenu P-1: a synthetic silence packet already carries final stream times (see CPacket::
		// bBDNavSilence) -- do not shift it by m_rtStart and do not re-time it through the clip
		// epoch logic, or the fill would land at the wrong position again.
		if (!p->bBDNavSilence) {
			p->rtStart -= m_rtStart;
			p->rtStop -= m_rtStart;
		}

		ASSERT(p->rtStart <= p->rtStop);

		if (m_bBDNavTiming && !p->bBDNavSilence) {
			BDNavTimePacket(p.get(), pPin);
		} else if (m_nBDNavMarkArm && !Contains(m_BDNavMarkTagged, p->TrackNumber)) {
			m_BDNavMarkTagged.push_back(p->TrackNumber);
			p->bBDNavMark = true;
			p->nBDNavMarkArm = m_nBDNavMarkArm;
		}
	}

	{
		CAutoLock cAutoLock(&m_csmtnew);

		auto it = m_mtnew.find(p->TrackNumber);
		if (it != m_mtnew.end()) {
			p->pmt = CreateMediaType(&(*it).second);
			m_mtnew.erase(it);
		}
	}

	if (!Contains(m_bDiscontinuitySent, p->TrackNumber)) {
		p->bDiscontinuity = TRUE;
	}

	DWORD TrackNumber = p->TrackNumber;
	BOOL bDiscontinuity = p->bDiscontinuity;

	// BDMenu diagnostic (2026-12-06, user-approved): the gap between two audio packets. A 32 ms AC3
	// frame means anything over ~300 ms is real starvation -- and it says whether the audio side went
	// quiet BEFORE the picture froze (clock stopped -> renderer waits) or after (reader stalled first).
	// 2026-12-09: threshold 300 -> 40 ms. The disc's fixed-position stutter (Poor Things, ~1 s before
	// the end of the searchlight intro) was invisible at 300 ms. 40 ms still leaves every normal DTS-HD
	// MA packet below the line (its frame is 1536 samples = 32 ms, measured 31-32 ms in the log) while
	// catching the 41.7 ms class of hole. A 20 ms first attempt reported every single frame.
	const REFERENCE_TIME rtDiagPts = p->rtStart;
	{
		const CMediaType& mtDiag = pPin->CurrentMediaType();
		if (m_bBDNavTiming && mtDiag.majortype == MEDIATYPE_Audio) {
			const DWORD nowTick = ::GetTickCount();
			if (m_dwBDNavAudioDeliverTick && nowTick - m_dwBDNavAudioDeliverTick >= 40 && m_nBDNavDeliverLogs < 80) {
				m_nBDNavDeliverLogs++;
				CString m;
				m.Format(L"splitter: audio pin %u delivery gap %u ms (next pts %.3f s)",
					TrackNumber, nowTick - m_dwBDNavAudioDeliverTick, rtDiagPts / 1e7);
				OnBDNavLog(m);
			}
			m_dwBDNavAudioDeliverTick = nowTick;
		}
	}

#if defined(DEBUG_OR_LOG) && 0
	DLog(L"[%u]: d%d s%d p%d, b=%Iu, [%20I64d - %20I64d]",
		  p->TrackNumber,
		  p->bDiscontinuity, p->bSyncPoint, p->rtStart != INVALID_TIME && p->rtStart < 0,
		  p->GetCount(), p->rtStart, p->rtStop);
#endif

	const DWORD dwDeliverT0 = ::GetTickCount();
	hr = pPin->QueuePacket(std::move(p));

	// BDMenu diagnostic (2026-12-06, user-approved): how long did handing this packet to the pin block?
	// A pin that blocks here is waiting for its downstream (decoder / renderer allocator) -- a completely
	// different cause than the reader having no data, and the frame counter cannot tell the two apart.
	const DWORD dwDeliverMs = ::GetTickCount() - dwDeliverT0;
	if (dwDeliverMs >= 300 && m_bBDNavTiming && m_nBDNavDeliverLogs < 80) {
		m_nBDNavDeliverLogs++;
		const CMediaType& mtDiag = pPin->CurrentMediaType();
		// BDMenu diagnostic (2026-12-08, user-approved): record what the block looked like from THIS
		// side. A blocked QueuePacket() alone cannot tell "downstream is not draining" from "disc read
		// is slow"; the pin's own queue depth separates them, and an unconsumed media type for this
		// track is the signature of H-3 (RenameOutputPin(..., FALSE) leaves the downstream on the old
		// type until new samples arrive). state: 0=stopped 1=paused 2=running.
		bool bNewTypePending = false;
		{
			CAutoLock cAutoLockMt(&m_csmtnew);
			bNewTypePending = m_mtnew.find(TrackNumber) != m_mtnew.end();
		}
		CString m;
		m.Format(L"splitter: deliver blocked %u ms on pin %u (%s), pts %.3f s, queued %u pkt, state %d, newtype_pending %d",
			dwDeliverMs, TrackNumber,
			mtDiag.majortype == MEDIATYPE_Audio ? L"audio" : (mtDiag.majortype == MEDIATYPE_Video ? L"video" : L"other"),
			rtDiagPts / 1e7, (unsigned)pPin->GetQueuedPackets(), (int)m_State, bNewTypePending ? 1 : 0);
		OnBDNavLog(m);
	}

	if (S_OK != hr) {
		auto it = std::find(m_pActivePins.begin(), m_pActivePins.end(), pPin);
		if (it != m_pActivePins.end()) {
			m_pActivePins.erase(it);
		}

		if (m_pActivePins.size()) { // only die when all pins are down
			hr = S_OK;
		}

		return hr;
	}

	if (bDiscontinuity) {
		m_bDiscontinuitySent.push_back(TrackNumber);
	}

	return hr;
}

HRESULT CBaseSplitterFilter::BreakConnect(PIN_DIRECTION dir, CBasePin* pPin)
{
	CheckPointer(pPin, E_POINTER);

	if (dir == PINDIR_INPUT) {
		DeleteOutputs();
	} else if (dir == PINDIR_OUTPUT) {
	} else {
		return E_UNEXPECTED;
	}

	return S_OK;
}

HRESULT CBaseSplitterFilter::CompleteConnect(PIN_DIRECTION dir, CBasePin* pPin)
{
	CheckPointer(pPin, E_POINTER);

	if (dir == PINDIR_INPUT) {
		CBaseSplitterInputPin* pIn = static_cast<CBaseSplitterInputPin*>(pPin);

		HRESULT hr;

		CComPtr<IAsyncReader> pAsyncReader;
		if (FAILED(hr = pIn->GetAsyncReader(&pAsyncReader))
				|| FAILED(hr = DeleteOutputs())
				|| FAILED(hr = CreateOutputs(pAsyncReader))) {
			return hr;
		}

		SortOutputPin();
		ChapSort();

		m_pSyncReader = pAsyncReader;
	} else if (dir == PINDIR_OUTPUT) {
		m_pRetiredOutputs.clear();
	} else {
		return E_UNEXPECTED;
	}

	return S_OK;
}

int CBaseSplitterFilter::GetPinCount()
{
	return (m_pInput ? 1 : 0) + (int)m_pOutputs.size();
}

CBasePin* CBaseSplitterFilter::GetPin(int n)
{
	CAutoLock cAutoLock(this);

	if (n >= 0 && n < (int)m_pOutputs.size()) {
		auto it = m_pOutputs.begin();
		std::advance(it, n);

		return (*it).get();
	}

	if (n == (int)m_pOutputs.size() && m_pInput) {
		return m_pInput.get();
	}

	return nullptr;
}

STDMETHODIMP CBaseSplitterFilter::Stop()
{
	CAutoLock cAutoLock(this);

	DeliverBeginFlush();
	// BDMenu D-8: give the filter a chance to release a reader that is blocked waiting for data the
	// disc will not deliver (BD-J still menu). Must happen BEFORE the blocking CallWorker below.
	OnStopping();
	CallWorker(CMD_EXIT);
	DeliverEndFlush();

	HRESULT hr;
	if (FAILED(hr = __super::Stop())) {
		return hr;
	}

	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::Pause()
{
	CAutoLock cAutoLock(this);

	FILTER_STATE fs = m_State;

	HRESULT hr;
	if (FAILED(hr = __super::Pause())) {
		return hr;
	}

	if (fs == State_Stopped) {
		Create();
	}

	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::Run(REFERENCE_TIME tStart)
{
	CAutoLock cAutoLock(this);

	HRESULT hr;
	if (FAILED(hr = __super::Run(tStart))) {
		return hr;
	}

	return S_OK;
}

// IFileSourceFilter

STDMETHODIMP CBaseSplitterFilter::Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt)
{
	CheckPointer(pszFileName, E_POINTER);

	m_fn = pszFileName;
	HRESULT hr = E_FAIL;
	CComPtr<IAsyncReader> pAsyncReader;

	if (BuildPlaylist(pszFileName, m_Items)) {
		pAsyncReader = (IAsyncReader*)DNew CAsyncFileReader(m_Items, hr);
	} else {
		pAsyncReader = (IAsyncReader*)DNew CAsyncFileReader(pszFileName, hr, m_nFlag & SOURCE_SUPPORT_URL);
	}

	if (FAILED(hr)
			|| FAILED(hr = DeleteOutputs())
			|| FAILED(hr = CreateOutputs(pAsyncReader))) {
		m_fn.Empty();
		return hr;
	}

	SortOutputPin();

	CHdmvClipInfo::CPlaylistChapter Chapters;
	if (BuildChapters(pszFileName, m_Items, Chapters)) {
		int i = 1;
		for (const auto& chap : Chapters) {
			CString str;
			if (chap.m_nMarkType == CHdmvClipInfo::EntryMark) {
				if (!chap.m_strTitle.IsEmpty()) {
					str = chap.m_strTitle;
				} else {
					str.Format(L"Chapter %d", i);
				}
				ChapAppend(chap.m_rtTimestamp, str);
				i++;
			}
		}
	}

	ChapSort();

	m_pSyncReader = pAsyncReader;

	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::GetCurFile(LPOLESTR* ppszFileName, AM_MEDIA_TYPE* pmt)
{
	CheckPointer(ppszFileName, E_POINTER);

	size_t nCount = m_fn.GetLength() + 1;
	*ppszFileName = (LPOLESTR)CoTaskMemAlloc(nCount * sizeof(WCHAR));
	CheckPointer(*ppszFileName, E_OUTOFMEMORY);

	wcscpy_s(*ppszFileName, nCount, m_fn);
	return S_OK;
}

LPCWSTR CBaseSplitterFilter::GetPartFilename(IAsyncReader* pAsyncReader)
{
	CComQIPtr<IFileHandle> pFH = pAsyncReader;
	return pFH && pFH->IsValidFileName() ? pFH->GetFileName() : m_fn.GetString();
}

// IMediaSeeking

STDMETHODIMP CBaseSplitterFilter::GetCapabilities(DWORD* pCapabilities)
{
	return pCapabilities ? *pCapabilities =
			   AM_SEEKING_CanGetStopPos|
			   AM_SEEKING_CanGetDuration|
			   AM_SEEKING_CanSeekAbsolute|
			   AM_SEEKING_CanSeekForwards|
			   AM_SEEKING_CanSeekBackwards, S_OK : E_POINTER;
}

STDMETHODIMP CBaseSplitterFilter::CheckCapabilities(DWORD* pCapabilities)
{
	CheckPointer(pCapabilities, E_POINTER);
	if (*pCapabilities == 0) {
		return S_OK;
	}
	DWORD caps;
	GetCapabilities(&caps);
	if ((caps&*pCapabilities) == 0) {
		return E_FAIL;
	}
	if (caps == *pCapabilities) {
		return S_OK;
	}
	return S_FALSE;
}

STDMETHODIMP CBaseSplitterFilter::IsFormatSupported(const GUID* pFormat)
{
	return !pFormat ? E_POINTER : *pFormat == TIME_FORMAT_MEDIA_TIME ? S_OK : S_FALSE;
}

STDMETHODIMP CBaseSplitterFilter::QueryPreferredFormat(GUID* pFormat)
{
	return GetTimeFormat(pFormat);
}

STDMETHODIMP CBaseSplitterFilter::GetTimeFormat(GUID* pFormat)
{
	return pFormat ? *pFormat = TIME_FORMAT_MEDIA_TIME, S_OK : E_POINTER;
}

STDMETHODIMP CBaseSplitterFilter::IsUsingTimeFormat(const GUID* pFormat)
{
	return IsFormatSupported(pFormat);
}

STDMETHODIMP CBaseSplitterFilter::SetTimeFormat(const GUID* pFormat)
{
	return S_OK == IsFormatSupported(pFormat) ? S_OK : E_INVALIDARG;
}

STDMETHODIMP CBaseSplitterFilter::GetDuration(LONGLONG* pDuration)
{
	CheckPointer(pDuration, E_POINTER);

	if (m_rtDuration <= 0) {
		return E_FAIL;
	}

	*pDuration = m_rtDuration;
	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::GetStopPosition(LONGLONG* pStop)
{
	return GetDuration(pStop);
}

STDMETHODIMP CBaseSplitterFilter::GetCurrentPosition(LONGLONG* pCurrent)
{
	return E_NOTIMPL;
}

STDMETHODIMP CBaseSplitterFilter::ConvertTimeFormat(LONGLONG* pTarget, const GUID* pTargetFormat, LONGLONG Source, const GUID* pSourceFormat)
{
	return E_NOTIMPL;
}

STDMETHODIMP CBaseSplitterFilter::SetPositions(LONGLONG* pCurrent, DWORD dwCurrentFlags, LONGLONG* pStop, DWORD dwStopFlags)
{
	return SetPositionsInternal(this, pCurrent, dwCurrentFlags, pStop, dwStopFlags);
}

STDMETHODIMP CBaseSplitterFilter::GetPositions(LONGLONG* pCurrent, LONGLONG* pStop)
{
	if (pCurrent) {
		*pCurrent = m_rtCurrent;
	}
	if (pStop) {
		*pStop = m_rtStop;
	}
	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::GetAvailable(LONGLONG* pEarliest, LONGLONG* pLatest)
{
	if (pEarliest) {
		*pEarliest = 0;
	}
	return GetDuration(pLatest);
}

STDMETHODIMP CBaseSplitterFilter::SetRate(double dRate)
{
	return dRate > 0 ? m_dRate = dRate, S_OK : E_INVALIDARG;
}

STDMETHODIMP CBaseSplitterFilter::GetRate(double* pdRate)
{
	return pdRate ? *pdRate = m_dRate, S_OK : E_POINTER;
}

STDMETHODIMP CBaseSplitterFilter::GetPreroll(LONGLONG* pllPreroll)
{
	return pllPreroll ? *pllPreroll = 0, S_OK : E_POINTER;
}

HRESULT CBaseSplitterFilter::SetPositionsInternal(void* id, LONGLONG* pCurrent, DWORD dwCurrentFlags, LONGLONG* pStop, DWORD dwStopFlags)
{
	CAutoLock cAutoLock(this);

	if (!pCurrent && !pStop
			|| (dwCurrentFlags&AM_SEEKING_PositioningBitsMask) == AM_SEEKING_NoPositioning
			&& (dwStopFlags&AM_SEEKING_PositioningBitsMask) == AM_SEEKING_NoPositioning) {
		return S_OK;
	}

	REFERENCE_TIME
	rtCurrent = m_rtCurrent,
	rtStop = m_rtStop;

	if (pCurrent)
		switch (dwCurrentFlags&AM_SEEKING_PositioningBitsMask) {
			case AM_SEEKING_NoPositioning:
				break;
			case AM_SEEKING_AbsolutePositioning:
				rtCurrent = *pCurrent;
				break;
			case AM_SEEKING_RelativePositioning:
			case AM_SEEKING_IncrementalPositioning:
				rtCurrent = rtCurrent + *pCurrent;
				break;
		}

	if (pStop)
		switch (dwStopFlags&AM_SEEKING_PositioningBitsMask) {
			case AM_SEEKING_NoPositioning:
				break;
			case AM_SEEKING_AbsolutePositioning:
				rtStop = *pStop;
				break;
			case AM_SEEKING_RelativePositioning:
				rtStop += *pStop;
				break;
			case AM_SEEKING_IncrementalPositioning:
				rtStop = rtCurrent + *pStop;
				break;
		}

	if (m_rtCurrent == rtCurrent && m_rtStop == rtStop) {
		return S_OK;
	}

	if (m_rtLastStart == rtCurrent && m_rtLastStop == rtStop && !Contains(m_LastSeekers, id)) {
		m_LastSeekers.push_back(id);
		return S_OK;
	}

	m_rtLastStart = rtCurrent;
	m_rtLastStop = rtStop;
	m_LastSeekers.clear();
	m_LastSeekers.push_back(id);

	DLog(L"CBaseSplitterFilter() : Seek Started %I64d", rtCurrent);

	m_rtNewStart = m_rtCurrent = rtCurrent;
	m_rtNewStop = rtStop;

	if (ThreadExists()) {
		DeliverBeginFlush();
		CallWorker(CMD_SEEK);
		DeliverEndFlush();
	}

	DLog(L"CBaseSplitterFilter() : Seek Ended");

	return S_OK;
}

// IAMOpenProgress

STDMETHODIMP CBaseSplitterFilter::QueryProgress(LONGLONG* pllTotal, LONGLONG* pllCurrent)
{
	CheckPointer(pllTotal, E_POINTER);
	CheckPointer(pllCurrent, E_POINTER);

	*pllTotal = 100;
	*pllCurrent = m_nOpenProgress;

	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::AbortOperation()
{
	m_fAbort = true;
	return S_OK;
}

// IAMMediaContent

STDMETHODIMP CBaseSplitterFilter::get_AuthorName(BSTR* pbstrAuthorName)
{
	return GetProperty(L"AUTH", pbstrAuthorName);
}

STDMETHODIMP CBaseSplitterFilter::get_Title(BSTR* pbstrTitle)
{
	return GetProperty(L"TITL", pbstrTitle);
}

STDMETHODIMP CBaseSplitterFilter::get_Rating(BSTR* pbstrRating)
{
	return GetProperty(L"RTNG", pbstrRating);
}

STDMETHODIMP CBaseSplitterFilter::get_Description(BSTR* pbstrDescription)
{
	return GetProperty(L"DESC", pbstrDescription);
}

STDMETHODIMP CBaseSplitterFilter::get_Copyright(BSTR* pbstrCopyright)
{
	return GetProperty(L"CPYR", pbstrCopyright);
}

// IAMExtendedSeeking

STDMETHODIMP CBaseSplitterFilter::get_ExSeekCapabilities(long* pExCapabilities)
{
	CheckPointer(pExCapabilities, E_POINTER);
	*pExCapabilities = AM_EXSEEK_CANSEEK;
	if (ChapGetCount()) {
		*pExCapabilities |= AM_EXSEEK_MARKERSEEK;
	}
	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::get_MarkerCount(long* pMarkerCount)
{
	CheckPointer(pMarkerCount, E_POINTER);
	*pMarkerCount = (long)ChapGetCount();
	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::get_CurrentMarker(long* pCurrentMarker)
{
	CheckPointer(pCurrentMarker, E_POINTER);
	REFERENCE_TIME rt = m_rtCurrent;
	long i = ChapLookup(&rt);
	if (i < 0) {
		return E_FAIL;
	}
	*pCurrentMarker = i+1;
	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::GetMarkerTime(long MarkerNum, double* pMarkerTime)
{
	CheckPointer(pMarkerTime, E_POINTER);
	REFERENCE_TIME rt;
	if (FAILED(ChapGet((int)MarkerNum-1, &rt))) {
		return E_FAIL;
	}
	*pMarkerTime = (double)rt / 10000000;
	return S_OK;
}

STDMETHODIMP CBaseSplitterFilter::GetMarkerName(long MarkerNum, BSTR* pbstrMarkerName)
{
	return ChapGet((int)MarkerNum-1, nullptr, pbstrMarkerName);
}

// IKeyFrameInfo

STDMETHODIMP CBaseSplitterFilter::GetKeyFrameCount(UINT& nKFs)
{
	return E_NOTIMPL;
}

STDMETHODIMP CBaseSplitterFilter::GetKeyFrames(const GUID* pFormat, REFERENCE_TIME* pKFs, UINT& nKFs)
{
	return E_NOTIMPL;
}

// IBufferInfo

STDMETHODIMP_(int) CBaseSplitterFilter::GetCount()
{
	CAutoLock cAutoLock(m_pLock);

	return (int)m_pOutputs.size();
}

STDMETHODIMP CBaseSplitterFilter::GetStatus(int i, int& samples, int& size)
{
	CAutoLock cAutoLock(m_pLock);

	if (i >= 0 && i < static_cast<int>(m_pOutputs.size())) {
		auto it = m_pOutputs.begin();
		std::advance(it, i);

		auto& pPin = *it;
		samples = pPin->QueueCount();
		size = pPin->QueueSize();
		return pPin->IsConnected() ? S_OK : S_FALSE;
	}

	return E_INVALIDARG;
}

STDMETHODIMP_(DWORD) CBaseSplitterFilter::GetPriority()
{
	return m_priority;
}

// CExFilterConfig

STDMETHODIMP CBaseSplitterFilter::Flt_GetInt(LPCSTR field, int *value)
{
	CheckPointer(value, E_POINTER);

	if (strcmp(field, "queueDuration") == 0) {
		*value = m_iQueueDuration;
		return S_OK;
	}

	//if (strcmp(field, "networkTimeout") == 0) {
	//	*value = m_iNetworkTimeout;
	//	return S_OK;
	//}

	return E_INVALIDARG;
}

STDMETHODIMP CBaseSplitterFilter::Flt_GetInt64(LPCSTR field, __int64 *value)
{
	CheckPointer(value, E_POINTER);

	if (!strcmp(field, "version")) {
		*value  = ((uint64_t)MPC_VERSION_MAJOR << 48)
			| ((uint64_t)MPC_VERSION_MINOR << 32)
			| ((uint64_t)MPC_VERSION_PATCH << 16)
			| ((uint64_t)MPC_VERSION_REV);
		return S_OK;
	}

	return E_INVALIDARG;
}

STDMETHODIMP CBaseSplitterFilter::Flt_SetInt(LPCSTR field, int value)
{
	if (strcmp(field, "queueDuration") == 0) {
		if (value < QUEUE_DURATION_MIN || value > QUEUE_DURATION_MAX) {
			return E_INVALIDARG;
		}
		m_iQueueDuration = value;
		return S_OK;
	}

	//if (strcmp(field, "networkTimeout") == 0) {
	//	if (value < NETWORK_TIMEOUT_MIN || value > NETWORK_TIMEOUT_MAX) {
	//		return E_INVALIDARG;
	//	}
	//	m_iNetworkTimeout = value;
	//	return S_OK;
	//}

	return E_INVALIDARG;
}

void CBaseSplitterFilter::SortOutputPin()
{
	// Sorting output pin - video at the beginning of the list.

	std::list<std::unique_ptr<CBaseSplitterOutputPin>> pVideoOutputs;
	std::list<std::unique_ptr<CBaseSplitterOutputPin>> pOtherOutputs;

	for (auto& pPin : m_pOutputs) {
		CMediaType mt;
		if (SUCCEEDED(pPin->GetMediaType(0, &mt))) {
			if (mt.majortype == MEDIATYPE_Video) {
				pVideoOutputs.emplace_back(std::move(pPin));
			} else {
				pOtherOutputs.emplace_back(std::move(pPin));
			}
		}
	}
	m_pOutputs.clear();

	for (auto& pPin : pVideoOutputs) {
		m_pOutputs.emplace_back(std::move(pPin));
	}

	for (auto& pPin : pOtherOutputs) {
		m_pOutputs.emplace_back(std::move(pPin));
	}
}
