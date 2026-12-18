/*
 * IBDNavSource.h - private interface between the MPC-BE BDMenu navigation source
 * (CBDNavReader) and the MPEG splitter.
 * License: GPLv3 (same as MPC-BE)
 */

#pragma once

// The navigation source increments the flush generation when the user made the disc jump
// (menu button, top menu, chapter). Bytes from FlushPos on belong to the new position:
// the splitter flushes everything downstream when its read position reaches FlushPos
// and re-times the new data to the current stream time.
interface __declspec(uuid("A4F3C1D2-6B7E-4F0A-9C3D-BD0A7E11F1A5"))
IBDNavSource : public IUnknown
{
	STDMETHOD_(LONG, GetFlushGeneration)(LONGLONG* pFlushPos) PURE;

	// Time markers (title/playlist start, seek points). The splitter reports the stream time
	// of the first packet at/after the marker byte position -> seek bar / time display.
	STDMETHOD(GetNextMarker)(LONG afterId, LONG* pId, LONGLONG* pPos) PURE;   // S_OK if a marker with id > afterId exists
	STDMETHOD(SetMarkerTime)(LONG id, REFERENCE_TIME rt) PURE;

	// stream times sent downstream: rtVideo = stop time of the latest VIDEO packet (read-ahead limit; the
	// latest one, not the maximum: one packet with a bad time stamp must not stop the reading),
	// rtMax = latest stop time of any packet (when a graph segment has played out)
	STDMETHOD(SetDeliveredTime)(REFERENCE_TIME rtVideo, REFERENCE_TIME rtMax) PURE;

	// diagnostics from the splitter -> bdnav.log (rate limited)
	STDMETHOD(Log)(LPCWSTR line) PURE;

	// clip boundaries inside one graph: the streams of the next clip differ (other audio codec, other
	// audio / subtitle streams) but the graph can stay. From byte position *pPos on, the data belongs to
	// the clip described by pszClipInfo (temp copy of BDMV\CLIPINF\xxxxx.clpi). S_OK if one with id > afterId exists.
	STDMETHOD(GetNextClipChange)(LONG afterId, LONG* pId, LONGLONG* pPos, LPWSTR pszClipInfo, int cch) PURE;
	// the splitter applied the clip change (S_OK) or cannot (failure: the navigation rebuilds the graph)
	STDMETHOD(ClipChangeDone)(LONG id, HRESULT hr) PURE;
	// bytes produced by the navigation so far (stream size available for reading)
	STDMETHOD_(LONGLONG, GetAvailableBytes)() PURE;
	// the splitter scans new data for streams (clip change): read ahead without the playback limits
	STDMETHOD(SetDetecting)(BOOL bDetecting) PURE;
	// the graph was stopped / seeked (stream time restarted): stream times so far move by rtDelta
	STDMETHOD(ShiftStreamTime)(REFERENCE_TIME rtDelta) PURE;

	// BDMenu D-8 (2026-12-07): the splitter is about to stop. The navigation's Read() waits for data
	// that a BD-J still/menu may never produce, so without this the splitter's Stop() ->
	// CallWorker(CMD_EXIT) would wait forever for a demux thread parked inside that wait.
	// Implementations must make a pending Read() return E_FAIL promptly; the flag is cleared when
	// the stream is started again.
	STDMETHOD(AbortRead)() PURE;
};
