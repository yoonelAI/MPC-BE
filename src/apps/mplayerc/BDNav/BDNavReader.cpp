/*
 * BDNavReader.cpp - DirectShow source filter for the libbluray navigation stream (MPC-BE BDMenu)
 * License: GPLv3 (same as MPC-BE)
 */

// P5 snapshot (2026-12-05) known issues in this read-ahead/throttle logic -- see HANDOVER.md for the
// full diagnosis, evidence and candidate fixes. Not re-fixed here on purpose: the candidate fix below
// is an architecture-level change (continuous shallow read-ahead instead of the discrete on/off gate
// this file currently implements), not a small patch, and needs a dedicated round of its own.
//   1. KARA-style discs where the disc itself pops its own menu are ~1-2 s slower to show it than an
//      earlier interim version achieved (that version let other discs' menu buttons appear too early;
//      the two have not yet been reconciled).
//   2. A short intro clip (e.g. Once a Thief, ~15.6 s) can be read through almost entirely, in well
//      under 100 ms of wall-clock time, before the DirectShow graph is even built -- this file's time-
//      based throttle (BDNAV_MAXAHEAD below) has nothing to compare against until the splitter starts
//      reporting playback progress, so only the much coarser byte-count gate (BDNAV_MAXSTORESIZE) applies
//      during that window. Confirmed with millisecond-precision logs (BDNavigator::DescribeNavPosition()),
//      not a theory.
//   3. A brief (<1 s) stall right after entering a menu's background video on some discs (e.g. 倩女幽魂,
//      龙虎风云), traced to the read-ahead throttle releasing while the buffer happens to be thin and a
//      disc read that moment is a little slower than usual.
// All three are facets of the same discrete, on/off throttle design below, not three unrelated bugs.

#include "stdafx.h"
#include "BDNavReader.h"
#include "BDNavigator.h"

#define BDNAV_MAXSTORESIZE  (1 * MEGABYTE)   // unread TS data before the reader thread waits (low-bitrate menus: about 3 s)
#define BDNAV_WAKESTORESIZE (64 * MEGABYTE)  // ... while a user seek waits for the reader
#define BDNAV_KEEPBEHIND    (10 * MEGABYTE)  // data kept behind the read position (clip change: the splitter reads up to 6 MB ahead and comes back)
#define BDNAV_READSIZE      (6144 * 8)        // 8 aligned units = 256 BD-TS packets (short lock hold)
// read at most this far ahead of playback (media time). The disc navigation (BD-J menus, HDMV timers,
// seamless menu loops) works on the read position: with low-bitrate menu clips the splitter would
// otherwise accept a minute of data and every menu action would be delayed by that much.
#define BDNAV_MAXAHEAD      (25000000LL)      // 2.5 s
// BDMenu diagnostic -> fix (2026-12-04 freeze): the read-ahead throttle above only looks at how far
// delivered data is ahead of playback, never at how much of that data is actually still sitting in
// our own buffer. A soft clip switch can leave the buffer thin (confirmed in logs: as low as 20-140 KB
// right after a switch, against a normal few-hundred-KB cushion) while "ahead" still reads large (the
// switch itself does not reset "ahead" to zero) -- the throttle then keeps the reader asleep exactly
// while the buffer is thinnest, and a single slightly slow disc read during that window drains it to
// zero: a real, visible freeze (confirmed: frame-drawn counter genuinely stops advancing for about a
// second at that moment). The fix is not to read further ahead in general (that is what the throttle
// exists to prevent -- it is there on purpose, see the comment above) but to never let the buffer
// itself run dry: if what is already buffered is below this floor, keep reading regardless of "ahead".
// BDMenu diagnostic -> retry (2026-12-05, 龙虎风云 + 倩女幽魂 soft-switch stalls): the 512 KB floor above
// was tried once and reverted -- during perfectly normal steady playback the buffer routinely sits
// anywhere in the 0-0.5 MB range on its own, so a 512 KB floor was almost always active and defeated
// the throttle nearly all the time (confirmed: constant engage/release thrashing, no real benefit).
// Today's fresh "stall check ... NOT ADVANCING" evidence on two different discs pins the actual freeze
// moment to a much thinner buffer: 20-120 KB, right as the read-ahead throttle wakes up again after
// holding the reader back for 20-30 s. 512 KB was simply set far above where the real risk is -- a
// floor near that thin-dip range itself should only engage exactly when a dip is about to bottom out,
// not during ordinary fluctuation. Trying a much lower floor instead of abandoning the idea.
#define BDNAV_LOWBUFFER     (96 * 1024)       // 96 KB: just above the 20-120 KB range seen at the real stall moment
// BDMenu D-10 (2026-12-07): clock watchdog for the read-ahead throttle below. That throttle compares
// "delivered video" against the graph clock, but with the MPC Audio Renderer the clock is driven by
// sample consumption: after a seek it can stop advancing while the audio side is still starved. The
// throttle then keeps the reader parked forever (delivered - now never shrinks) and playback never
// resumes -- measured 2026-12-07: picture frozen (frames drawn +0), audio pin delivery gap 13547 ms.
// With the system DirectSound renderer the clock follows the device position and does resume, which
// is why the same disc and the same seek do not freeze there. If the clock has not moved for this
// long while the graph is running, let the reader continue so the audio data it waits for gets read.
#define BDNAV_CLOCK_STALL_MS     800
#define BDNAV_WATCHDOG_MAXUNREAD (8 * MEGABYTE)   // stop releasing once this much is buffered

// BDMenu P5 -> P6 prep (2026-12-05, mpv-style shallow read-ahead, first slice): BDNAV_MAXAHEAD above
// only ever applies once the splitter has demuxed something and reported a delivered-time value --
// before that (first open, or right after a rebuild, while the new graph is still being built) this
// reader is bounded only by the much coarser byte-count gate (BDNAV_MAXSTORESIZE), which let a short
// intro clip (e.g. Once a Thief, 15.6 s / ~1.5 MB) be read through in well under 100 ms of wall-clock
// time -- confirmed with millisecond-precision logs, not a theory (see HANDOVER.md). The disc's own
// navigation position (bdnav_tell_time(), what CBDNavigator::NowPts() returns) is available from the
// moment the disc opens, with no graph required, so it can stand in for the missing delivered-time
// value: compare how far navigation has moved through the disc's own timeline against how much real
// (wall-clock) time has actually passed since this read segment started. A 1x disc plays its own
// timeline at the same rate as wall-clock time, so a large gap between the two means navigation is
// running far ahead of where normal playback would be -- same idea as BDNAV_MAXAHEAD, just using a
// clock that exists before the graph does. Deliberately smaller than BDNAV_MAXAHEAD (closer to mpv's
// own default read-ahead target): this phase has no menu/BD-J interaction happening yet, so there is
// no equivalent of BDNAV_MAXAHEAD's "keep clicks responsive" reason to allow a bigger cushion here.
#define BDNAV_PREGRAPH_MAXAHEAD_MS  (1500)    // 1.5 s, in the disc's own 90 kHz timeline vs wall clock

//
// CBDNavStream
//

CBDNavStream::CPacket::CPacket(const BYTE* p, ULONGLONG start, UINT size)
	: m_start(start)
	, m_end(start + size)
{
	m_buff = std::make_unique<BYTE[]>(size);
	memcpy(m_buff.get(), p, size);
}

CBDNavStream::~CBDNavStream()
{
	Clear();
}

void CBDNavStream::Clear()
{
	if (CAMThread::ThreadExists()) {
		CAMThread::CallWorker(CMD_EXIT);
		CAMThread::Close();
	}
	EmptyBuffer();
	m_pos = m_len = 0;
	m_SizeComplete = 0;
}

bool CBDNavStream::Start()
{
	m_bEndOfStream = FALSE;
	m_bSegmentEnd = FALSE;
	m_bDrainedPosted = FALSE;
	m_rtDelivered = -1;
	m_rtDeliveredMax = -1;
	m_bAheadLogged = 0;
	// BDMenu P5 -> P6 prep: mark when this read segment starts, see BDNAV_PREGRAPH_MAXAHEAD_MS above.
	m_dwSegmentStartTick = ::GetTickCount();
	CAMThread::Create();
	if (FAILED(CAMThread::CallWorker(CMD_INIT))) {
		Clear();
		return false;
	}

	// give the navigation some time to produce data for stream probing
	// (BD-J: the Java VM and the disc's Xlets start first, the first playlist can take several seconds)
	auto& nav = CBDNavigator::Get();
	const DWORD wait = nav.GetStartWaitMs();
	const DWORD start = ::GetTickCount();
	while (::GetTickCount() - start < wait && m_len < 512 * KILOBYTE && !m_bEndOfStream && !m_bSegmentEnd && nav.IsOpen()) {
		Sleep(20);
	}
	if (nav.IsBDJDisc()) {
		CString m;
		m.Format(L"stream: first data after %u ms (%.1f MB)", ::GetTickCount() - start, m_len / 1048576.0);
		BDNavLog(m);
	}
	return m_len > 0;
}

void CBDNavStream::Append(const BYTE* buff, UINT len)
{
	CAutoLock cPacketLock(&m_csPacketsLock);

	m_packets.emplace_back(buff, m_len, len);
	m_len += len;

	if (m_SizeComplete && m_len >= m_SizeComplete) {
		m_EventComplete.Set();
	}
}

ULONGLONG CBDNavStream::GetPacketsSize()
{
	CAutoLock cPacketLock(&m_csPacketsLock);
	return m_packets.empty() ? 0 : m_packets.back().m_end - m_packets.front().m_start;
}

ULONGLONG CBDNavStream::GetUnreadSize()
{
	// data not read by the splitter yet (the data kept behind the read position does not count)
	CAutoLock cPacketLock(&m_csPacketsLock);
	const ULONGLONG pos = m_pos;
	return m_len > pos ? m_len - pos : 0;
}

void CBDNavStream::CheckBuffer()
{
	if (m_RequestCmd == CMD_RUN) {
		CAutoLock cPacketLock(&m_csPacketsLock);
		if (m_pos > BDNAV_KEEPBEHIND) {
			while (!m_packets.empty() && m_packets.front().m_end < m_pos - BDNAV_KEEPBEHIND) {
				m_packets.pop_front();
			}
		}
	}
}

void CBDNavStream::TruncateUnread()
{
	// drop data that was buffered but not read yet (old position after a user jump)
	// NOTE: no m_csLock here: CAsyncRequest::Complete holds it while the splitter waits in Read()
	// for new data, which this (reader) thread has to deliver -> deadlock (P2-2, Poor Things)
	CAutoLock cPacketLock(&m_csPacketsLock);

	const ULONGLONG cut = ((m_pos + 191) / 192) * 192;
	{
		CAutoLock lockM(&m_csMarkers);
		while (!m_markers.empty() && m_markers.back().pos > cut) {
			m_markers.pop_back();
		}
		// a clip change stays valid for the data that follows (the format of the clip being read now)
		for (auto& c : m_clips) {
			if (c.pos > cut) {
				c.pos = cut;
			}
		}
	}
	if (cut >= m_len) {
		m_flushPos = (LONGLONG)m_len;
		InterlockedIncrement(&m_flushGen);
		return;
	}
	const ULONGLONG dropped = m_len - cut;
	while (!m_packets.empty() && m_packets.back().m_start >= cut) {
		m_packets.pop_back();
	}
	if (!m_packets.empty() && m_packets.back().m_end > cut) {
		m_packets.back().m_end = cut;
	}
	m_len = cut;
	m_flushPos = (LONGLONG)cut;
	InterlockedIncrement(&m_flushGen);

	CString msg;
	msg.Format(L"stream: dropped %.1f MB of buffered data after jump, flush #%ld at %llu", dropped / 1048576.0, m_flushGen, cut);
	BDNavLog(msg);
}

void CBDNavStream::EmptyBuffer()
{
	CAutoLock cPacketLock(&m_csPacketsLock);
	m_packets.clear();
	m_len = m_pos;
}

void CBDNavStream::SetDelivered(REFERENCE_TIME rtVideo, REFERENCE_TIME rtMax)
{
	m_rtDelivered = (rtVideo == INVALID_TIME) ? -1 : rtVideo;
	m_rtDeliveredMax = (rtMax == INVALID_TIME) ? -1 : rtMax;
	if (rtVideo != INVALID_TIME && rtMax != INVALID_TIME && rtMax - rtVideo > 60000000 && !InterlockedExchange(&m_bAheadLogged, 1)) {
		CString m;
		m.Format(L"stream: a packet ends %.1f s after the latest video packet (video %.3f s, max %.3f s)",
			(rtMax - rtVideo) / 1e7, rtVideo / 1e7, rtMax / 1e7);
		BDNavLog(m);
	}
}

REFERENCE_TIME CBDNavStream::GetDelivered() const
{
	const REFERENCE_TIME v = m_rtDelivered, mx = m_rtDeliveredMax;
	if (v < 0) {
		return mx;
	}
	return std::min<REFERENCE_TIME>(std::max(v, mx), v + 10000000);
}

DWORD CBDNavStream::ThreadProc()
{
	SetThreadPriority(m_hThread, THREAD_PRIORITY_ABOVE_NORMAL);

	auto& nav = CBDNavigator::Get();
	auto buff = std::make_unique<BYTE[]>(BDNAV_READSIZE);
	std::vector<CBDNavigator::Marker> markers;
	DWORD dwWaitStart = 0;
	bool  bWaitLogged = false;
	// BDMenu diagnostic (倩女幽魂 freeze after a soft clip switch, 2026-12-04): counts the periodic
	// "still waiting" heartbeat lines below, same lifetime/reset pattern as bWaitLogged above.
	int   nAheadHeartbeats = 0;
	// BDMenu diagnostic (倩女幽魂 freeze, 2026-12-04): the "engaged"/6 s-stuck/heartbeat logs above only
	// cover a throttle episode that lasts a while. A short one (under a second, the kind that could
	// show up on screen as a brief stutter right at a clip switch) currently leaves no trace at all --
	// it starts, nothing is logged, and it ends with dwWaitStart silently reset to 0. Log every episode
	// on the way OUT instead, with its real duration and the buffer state at that moment, regardless of
	// how short it was.
	// BDMenu (2026-12-08, user-approved): these throttle diagnostics used to carry a plain lifetime
	// budget. Measured on a real 4-minute session: all 200 lines were spent inside the FIRST 3.0
	// seconds (the intro/menu phase, where bWake toggles every iteration so dwWaitStart is reset
	// before the next engage), leaving the rest of the session -- the part that actually matters --
	// with no visibility at all. Rate limit instead: at most one line per 500 ms, matching the
	// stall-check cadence, with a total cap as a backstop. The same failure mode had already been
	// copied into nThrottleReleaseBudget and nSizeCompleteSkipBudget, so all three move together.
	static const DWORD kThrottleLogIntervalMs = 500;
	int   nThrottleReleaseBudget = 600;
	DWORD dwThrottleReleaseLogTick = 0;
	int   nThrottleEngageBudget = 600;
	DWORD dwThrottleEngageLogTick = 0;
	// BDMenu diagnostic -> retry (2026-12-05): logs every time the low-buffer bypass below actually
	// fires, so a retest can confirm it engages only near the real thin-dip moments and not constantly
	// (the failure mode that got the previous, much higher 512 KB floor reverted).
	int   nLowBufferBypassBudget = 200;
	// BDMenu P5 -> P6 prep (2026-12-05): logs every time the new pre-graph throttle (see
	// BDNAV_PREGRAPH_MAXAHEAD_MS above) actually engages, to see how often it fires and whether it
	// visibly changes how much of a short intro clip survives to be displayed.
	int   nPreGraphThrottleBudget = 200;
	// BDMenu P5 -> P6 prep (2026-12-06, 纵横四海 follow-up): the byte gate and both time gates below
	// are all skipped while m_SizeComplete is non-zero (a caller is blocked in Read() waiting for more
	// data than is currently buffered) -- new evidence shows the intro vanished before any detect scan
	// ran, so this checks the other candidate: whether m_SizeComplete was open the whole time, letting
	// every throttle in this loop sit unused during that burst.
	int   nSizeCompleteSkipBudget = 600;
	DWORD dwSizeCompleteSkipLogTick = 0;
	// diagnostics: playback slower than real time (stream time vs wall clock while running)
	DWORD dwSpeedTick = 0;
	REFERENCE_TIME rtSpeedStream = 0;
	int   nSpeedLogs = 0;
	// BDMenu D-10: clock watchdog state (see BDNAV_CLOCK_STALL_MS above)
	REFERENCE_TIME rtWatchNow = 0;
	DWORD dwWatchTick = 0;
	bool  bWatchInit = false;
	bool  bWatchdogLogged = false;

	for (;;) {
		m_RequestCmd = GetRequest();

		switch (m_RequestCmd) {
			default:
			case CMD_EXIT:
				Reply(S_OK);
				m_bEndOfStream = TRUE;
				m_EventComplete.Set();
				return 0;
			case CMD_STOP:
				Reply(S_OK);
				break;
			case CMD_INIT:
			case CMD_RUN:
				Reply(S_OK);

				m_bAbort = FALSE;   // BDMenu D-8: a new start clears the stop request of a previous graph

				while (!CheckRequest(nullptr) && !m_bEndOfStream && !m_bSegmentEnd) {
					const bool bWake = nav.IsSeekWake() || m_bDetecting;
					if (m_pOwner && nSpeedLogs < 3) {
						const DWORD tick = ::GetTickCount();
						const REFERENCE_TIME st = m_pOwner->GetStreamTimeNow();
						if (!m_pOwner->IsRunningNow() || !dwSpeedTick || st < rtSpeedStream) {
							dwSpeedTick = tick;
							rtSpeedStream = st;
						} else if (tick - dwSpeedTick >= 4000) {
							const double wall = (tick - dwSpeedTick) / 1000.0;
							const double played = (st - rtSpeedStream) / 1e7;
							if (played < wall * 0.7) {
								nSpeedLogs++;
								CString m;
								m.Format(L"playback: only %.1f s played in %.1f s (stream %.3f s, video demuxed to %.3f s, unread %.1f MB)",
									played, wall, st / 1e7, GetDeliveredVideo() / 1e7, GetUnreadSize() / 1048576.0);
								BDNavLog(m);
								if (played < wall * 0.4 && nav.RecentSoftSwitch()) {
									// stalled right after switching streams in the running graph: start over
									nav.RequestRebuild(L"playback stalled after switching clips in the running graph");
								}
							}
							dwSpeedTick = tick;
							rtSpeedStream = st;
						}
					}
					if (m_SizeComplete && nSizeCompleteSkipBudget > 0) {
						const DWORD tickSc = ::GetTickCount();
						if (tickSc - dwSizeCompleteSkipLogTick >= kThrottleLogIntervalMs) {
							dwSizeCompleteSkipLogTick = tickSc;
							nSizeCompleteSkipBudget--;
							CString msc;
							msc.Format(L"stream: m_SizeComplete=%llu active (unread %.1f KB) -- all read-ahead throttles skipped this iteration",
								(unsigned long long)m_SizeComplete, GetUnreadSize() / 1024.0);
							BDNavLog(msc);
						}
					}
					if (!m_SizeComplete && GetUnreadSize() > (bWake ? BDNAV_WAKESTORESIZE : BDNAV_MAXSTORESIZE)) {
						Sleep(10);
						continue;
					}
					if (!m_SizeComplete && m_pOwner && m_RequestCmd == CMD_RUN) {
						const REFERENCE_TIME delivered = GetDeliveredVideo();
						const REFERENCE_TIME now = m_pOwner->GetStreamTimeNow();
						// BDMenu P5 -> P6 prep (2026-12-05, first slice): no delivered-time value yet (first
						// open, or right after a rebuild, graph still being built) -- fall back to comparing
						// the disc's own navigation position against wall-clock time elapsed since this read
						// segment started, instead of leaving this window with no time-based limit at all.
						// See BDNAV_PREGRAPH_MAXAHEAD_MS above for the reasoning.
						if (delivered < 0 && !bWake) {
							const int64_t pts90k = nav.NowPts();
							if (pts90k >= 0) {
								const int64_t discMs = pts90k / 90;
								const int64_t wallMs = (int64_t)(::GetTickCount() - m_dwSegmentStartTick);
								const int64_t aheadMs = discMs - wallMs;
								if (aheadMs > BDNAV_PREGRAPH_MAXAHEAD_MS) {
									if (nPreGraphThrottleBudget > 0) {
										nPreGraphThrottleBudget--;
										CString mpg;
										mpg.Format(L"stream: pre-graph throttle (disc pos %.3f s, wall %.3f s, ahead %lld ms)",
											discMs / 1000.0, wallMs / 1000.0, aheadMs);
										BDNavLog(mpg);
									}
									Sleep(10);
									continue;
								}
							}
						}
						// BDMenu (2026-12-04): the low-buffer override tried here was reverted -- new logs from the
						// SAME reproducible freeze showed 0.4-0.55 MB still buffered at the exact moment playback
						// genuinely stopped advancing (confirmed independently via the renderer's own frame-drawn
						// counter, not just our own bookkeeping), which disproves "buffer ran dry" as the cause --
						// and because during ordinary steady playback the buffer routinely sits in this same thin
						// 0-0.5 MB range anyway, the override was essentially always active, which defeated this
						// throttle's actual purpose nearly all the time (visible as constant 100 ms engage/release
						// thrashing in the logs) for no benefit. The freeze itself looks like a renderer/audio-clock
						// stall, outside what this read loop controls; needs separate diagnosis next round.
						const ULONGLONG unreadNow = GetUnreadSize();
						// BDMenu D-10 / C2 (2026-12-07, user-approved): clock watchdog for the throttle below.
						// The throttle compares "delivered video" against the graph clock and assumes that clock
						// keeps moving. With the MPC Audio Renderer it is driven by sample consumption, so after a
						// seek it can stand still while the audio side is starved -- and the data that would
						// restart it is exactly what this loop is refusing to read. Holding the reader back can
						// never resolve that, so the only exit is to keep reading until the clock moves again.
						// Bounded by BDNAV_WATCHDOG_MAXUNREAD so a permanently dead clock cannot read the disc
						// through. Never active while paused: a standing clock is expected there.
						bool bClockFrozen = false;
						if (m_pOwner->IsRunningNow()) {
							const DWORD tickW = ::GetTickCount();
							if (!bWatchInit || now != rtWatchNow) {
								rtWatchNow = now;
								dwWatchTick = tickW;
								bWatchInit = true;
								bWatchdogLogged = false;   // the clock moved: a new stall episode may log again
							} else if (tickW - dwWatchTick >= BDNAV_CLOCK_STALL_MS) {
								bClockFrozen = true;
							}
						} else {
							bWatchInit = false;
							bWatchdogLogged = false;
						}
						if (bClockFrozen && unreadNow >= BDNAV_WATCHDOG_MAXUNREAD) {
							bClockFrozen = false;   // byte cap: keep the hold rather than read the disc through
						}
						if (bClockFrozen && !bWatchdogLogged) {
							bWatchdogLogged = true;
							// 2026-12-08: say whether the throttle was actually holding. A frozen clock is
							// also the symptom of a blocked delivery path (deliver blocked on the audio pin,
							// 45.7 s measured), where the throttle was never engaged at all -- then the old
							// wording "released the read-ahead throttle" was simply false and sent the
							// investigation after the wrong component.
							CString mw;
							mw.Format(L"stream: clock watchdog: stream %.3f s frozen for %u ms (video %.3f s, ahead %.3f s, unread %.1f MB, throttle %s)",
								now / 1e7, ::GetTickCount() - dwWatchTick, delivered / 1e7, (delivered - now) / 1e7, unreadNow / 1048576.0,
								dwWaitStart ? L"was holding - released" : L"was NOT holding - reader stuck elsewhere");
							BDNavLog(mw);
						}
						if (delivered >= 0 && delivered - now > BDNAV_MAXAHEAD && !bWake && unreadNow >= BDNAV_LOWBUFFER && !bClockFrozen) {
							const DWORD tick = ::GetTickCount();
							if (!dwWaitStart) {
								dwWaitStart = tick;
								// BDMenu diagnostic (倩女幽魂 freeze after a soft clip switch, 2026-12-04):
								// log the moment the read-ahead throttle engages, before the 6 s "stuck" notice
								// below, with the render state so the very first instant is on record too.
								// 2026-12-08: rate limited, see kThrottleLogIntervalMs above.
								if (nThrottleEngageBudget > 0 && tick - dwThrottleEngageLogTick >= kThrottleLogIntervalMs) {
									dwThrottleEngageLogTick = tick;
									nThrottleEngageBudget--;
									CString m0;
									m0.Format(L"stream: read-ahead throttle engaged (ahead %.3f s, video %.3f s, stream %.3f s, running=%d, unread %.1f MB)",
										(delivered - now) / 1e7, delivered / 1e7, now / 1e7, (int)m_pOwner->IsRunningNow(), GetUnreadSize() / 1048576.0);
									BDNavLog(m0);
								}
							} else if (!bWaitLogged && tick - dwWaitStart > 6000) {
								bWaitLogged = true;
								CString m;
								m.Format(L"stream: reading has waited for playback for 6 s (video %.3f s, max %.3f s, stream %.3f s)",
									delivered / 1e7, m_rtDeliveredMax / 1e7, now / 1e7);
								BDNavLog(m);
							} else if (tick - dwWaitStart > 6000 && (tick - dwWaitStart) % 1000 < 15 && nAheadHeartbeats < 40) {
								// BDMenu diagnostic: one line per second past the 6 s mark, confirms whether
								// the render clock ("stream") is advancing at all while the throttle holds,
								// or the freeze is a genuinely stuck graph clock (not just a buffered backlog).
								nAheadHeartbeats++;
								CString m2;
								m2.Format(L"stream: still waiting (%.1f s so far): video %.3f s, stream %.3f s, ahead %.3f s, running=%d, unread %.1f MB",
									(tick - dwWaitStart) / 1000.0, delivered / 1e7, now / 1e7, (delivered - now) / 1e7, (int)m_pOwner->IsRunningNow(), GetUnreadSize() / 1048576.0);
								BDNavLog(m2);
							}
							Sleep(10);
							continue;
						}
						if (delivered >= 0 && delivered - now > BDNAV_MAXAHEAD && !bWake && unreadNow < BDNAV_LOWBUFFER && nLowBufferBypassBudget > 0) {
							// the throttle would have engaged on "ahead" alone, but the buffer is already this
							// thin -- keep reading instead of waiting, so a slow disc read right now cannot
							// drain it to zero (that is the stall this bypass exists to prevent). Logged on
							// every occurrence (budget-limited) to see how often/when this actually fires.
							nLowBufferBypassBudget--;
							CString mlb;
							mlb.Format(L"stream: low-buffer bypass (ahead %.3f s, unread %.1f KB < floor, video %.3f s, stream %.3f s)",
								(delivered - now) / 1e7, unreadNow / 1024.0, delivered / 1e7, now / 1e7);
							BDNavLog(mlb);
						}
						const DWORD tickRel = ::GetTickCount();
						if (dwWaitStart && nThrottleReleaseBudget > 0 && tickRel - dwThrottleReleaseLogTick >= kThrottleLogIntervalMs) {
							dwThrottleReleaseLogTick = tickRel;
							nThrottleReleaseBudget--;
							CString m3;
							m3.Format(L"stream: read-ahead throttle released after %u ms (video %.3f s, stream %.3f s, unread %.1f MB)",
								tickRel - dwWaitStart, delivered / 1e7, now / 1e7, unreadNow / 1048576.0);
							BDNavLog(m3);
						}
						dwWaitStart = 0;
					}

					bool bEvent = false;
					bool bFlush = false;
					markers.clear();
					const int n = nav.ReadTS(buff.get(), BDNAV_READSIZE, bEvent, bFlush, markers);
					if (bFlush) {
						TruncateUnread();
					}
					if (n == CBDNavigator::kReadSegmentEnd) {
						// format change: this graph gets no more data (EOF after the buffered data)
						m_bSegmentEnd = TRUE;
						m_EventComplete.Set();
						BDNavLog(L"stream: end of graph segment (format change)");
						break;
					}
					if (n < 0) {
						m_bEndOfStream = TRUE;
						m_EventComplete.Set();
						break;
					}
					if (!markers.empty()) {
						CAutoLock lockM(&m_csMarkers);
						for (const auto& mk : markers) {
							if (mk.flags & CBDNavigator::kMarkClipChange) {
								m_clips.push_back({ m_nextClipId++, m_len, mk.clipInfo });
								while (m_clips.size() > 16) {
									m_clips.pop_front();
								}
								continue;
							}
							m_markers.push_back({ m_nextMarkerId++, m_len, mk.title90k, mk.dur90k, mk.playlist, mk.seq, mk.flags });
						}
						while (m_markers.size() > 64) {
							m_markers.pop_front();
						}
					}
					if (n > 0) {
						Append(buff.get(), (UINT)n);
					} else if (!bEvent) {
						Sleep(10); // still frame / waiting: keep the navigation VM running
					}
				}
				break;
		}
	}

	return 0;
}

HRESULT CBDNavStream::GetNextMarker(LONG afterId, LONG* pId, LONGLONG* pPos)
{
	CAutoLock lockM(&m_csMarkers);
	for (const auto& m : m_markers) {
		if (m.id > afterId) {
			if (pId) *pId = m.id;
			if (pPos) *pPos = (LONGLONG)m.pos;
			return S_OK;
		}
	}
	return S_FALSE;
}

HRESULT CBDNavStream::GetNextClipChange(LONG afterId, LONG* pId, LONGLONG* pPos, LPWSTR pszClipInfo, int cch)
{
	CAutoLock lockM(&m_csMarkers);
	for (const auto& c : m_clips) {
		if (c.id > afterId) {
			if (pId) *pId = c.id;
			if (pPos) *pPos = (LONGLONG)c.pos;
			if (pszClipInfo && cch > 0) {
				wcsncpy_s(pszClipInfo, cch, c.clipInfo, _TRUNCATE);
			}
			return S_OK;
		}
	}
	return S_FALSE;
}

HRESULT CBDNavStream::SetMarkerTime(LONG id, REFERENCE_TIME rt)
{
	CBDNavigator::Marker mk = {};
	{
		CAutoLock lockM(&m_csMarkers);
		auto it = std::find_if(m_markers.begin(), m_markers.end(), [id](const CMarker& m) { return m.id == id; });
		if (it == m_markers.end()) {
			return E_INVALIDARG;
		}
		mk.title90k = it->title90k;
		mk.dur90k   = it->dur90k;
		mk.playlist = it->playlist;
		mk.seq      = it->seq;
		mk.flags    = it->flags;
		m_markers.erase(m_markers.begin(), it + 1);
	}
	CBDNavigator::Get().AddAnchor(rt, mk);
	return S_OK;
}

HRESULT CBDNavStream::SetPointer(LONGLONG llPos)
{
	CAutoLock cAutoLock(&m_csLock);

	if (llPos < 0) {
		return E_FAIL;
	}

	m_pos = llPos;

	CAutoLock cPacketLock(&m_csPacketsLock);
	const __int64 start = m_packets.empty() ? 0 : m_packets.front().m_start;
	if (llPos < start) {
		return S_FALSE;
	}
	return S_OK;
}

HRESULT CBDNavStream::Read(PBYTE pbBuffer, DWORD dwBytesToRead, BOOL bAlign, LPDWORD pdwBytesRead)
{
	DWORD len = dwBytesToRead;
	BYTE* ptr = pbBuffer;

	for (;;) {
		if (m_pos + len > m_len) {
			m_SizeComplete = m_pos + len;
			// BDMenu D-8 (2026-12-07): m_bAbort is the only external exit. Without it a BD-J still menu
			// (which may never produce another byte) leaves the demux thread parked here forever while
			// CBaseSplitterFilter::Stop() waits for it in CallWorker(CMD_EXIT) -> the player cannot close.
			while (!m_bEndOfStream && !m_bSegmentEnd && !m_bAbort
					&& m_len < m_SizeComplete && !m_EventComplete.Wait(5));
			m_SizeComplete = 0;

			if (m_bAbort) {
				if (pdwBytesRead) {
					*pdwBytesRead = 0;
				}
				return E_FAIL;
			}

			if (m_bSegmentEnd && m_pos >= m_len && !m_bDrainedPosted) {
				m_bDrainedPosted = TRUE;
				CBDNavigator::Get().OnSegmentDrained();
			}
			if ((m_bEndOfStream || m_bSegmentEnd) && m_pos >= m_len) {
				if (pdwBytesRead) {
					*pdwBytesRead = 0;
				}
				return E_FAIL;
			}
		}

		CAutoLock cAutoLock(&m_csLock);
		CAutoLock cPacketLock(&m_csPacketsLock);

		if (m_pos + len > m_len && !m_bEndOfStream && !m_bSegmentEnd) {
			// the unread data was dropped after a user jump while we were waiting: wait for the new data
			// (a short read here would end the splitter's demux loop -> end of stream)
			continue;
		}

		auto it = m_packets.cbegin();
		while (it != m_packets.cend() && len > 0) {
			const auto& p = *it++;
			if (p.m_start <= m_pos && m_pos < p.m_end) {
				const DWORD size = (DWORD)std::min<ULONGLONG>(len, p.m_end - m_pos);
				memcpy(ptr, &p.m_buff.get()[m_pos - p.m_start], size);
				m_pos += size;
				ptr += size;
				len -= size;
			}
		}

		if (pdwBytesRead) {
			*pdwBytesRead = (DWORD)(ptr - pbBuffer);
		}

		CheckBuffer();

		return len == dwBytesToRead ? E_FAIL : (len > 0 ? S_FALSE : S_OK);
	}
}

LONGLONG CBDNavStream::Size(LONGLONG* pSizeAvailable)
{
	CAutoLock cAutoLock(&m_csLock);
	if (pSizeAvailable) {
		*pSizeAvailable = m_len;
	}
	return 0; // unknown total size -> streaming mode in the splitter
}

DWORD CBDNavStream::Alignment()
{
	return 1;
}

void CBDNavStream::Lock()
{
	m_csLock.Lock();
}

void CBDNavStream::Unlock()
{
	m_csLock.Unlock();
}

//
// CBDNavReader
//

CBDNavReader::CBDNavReader(IUnknown* pUnk, HRESULT* phr)
	: CAsyncReader(L"CBDNavReader", pUnk, &m_stream, phr, __uuidof(this))
{
	m_stream.m_pOwner = this;
	if (phr) {
		*phr = S_OK;
	}
}

CBDNavReader::~CBDNavReader()
{
	CBDNavigator::Get().ClearReader(this);
}

STDMETHODIMP CBDNavReader::ShiftStreamTime(REFERENCE_TIME rtDelta)
{
	m_rtLastStreamTime = 0;
	CBDNavigator::Get().ShiftStreamTimes(rtDelta);
	return S_OK;
}

STDMETHODIMP CBDNavReader::ClipChangeDone(LONG id, HRESULT hr)
{
	CBDNavigator::Get().OnClipChangeDone(hr);
	return S_OK;
}

STDMETHODIMP CBDNavReader::Log(LPCWSTR line)
{
	if (line && InterlockedDecrement(&m_nLogBudget) >= 0) {
		BDNavLog(line);
	}
	return S_OK;
}

REFERENCE_TIME CBDNavReader::GetStreamTimeNow()
{
	if (m_State == State_Running) {
		CRefTime t;
		if (SUCCEEDED(StreamTime(t))) {
			m_rtLastStreamTime = t.m_time;
		}
	}
	return m_rtLastStreamTime;
}

int CBDNavReader::RemainingMs()
{
	const REFERENCE_TIME last = m_stream.GetDelivered();
	if (last < 0) {
		return -1;
	}
	const REFERENCE_TIME d = last - GetStreamTimeNow();
	return d > 0 ? (int)std::min<REFERENCE_TIME>(d / 10000, 600000) : 0;
}

bool CBDNavReader::IsPlayedOut()
{
	if (!m_stream.IsDrained()) {
		return false;
	}
	const REFERENCE_TIME last = m_stream.GetDelivered();
	if (last < 0) {
		return true;
	}
	const REFERENCE_TIME now = GetStreamTimeNow();
	if (now + 300000 >= last) {
		CString m;
		m.Format(L"stream: played out (stream %.3f s, last sample %.3f s)", now / 1e7, last / 1e7);
		BDNavLog(m);
		return true;
	}
	return false;   // within 30 ms of the last sample
}

STDMETHODIMP CBDNavReader::NonDelegatingQueryInterface(REFIID riid, void** ppv)
{
	CheckPointer(ppv, E_POINTER);

	return
		QI(IFileSourceFilter)
		QI(IBDNavSource)
		__super::NonDelegatingQueryInterface(riid, ppv);
}

STDMETHODIMP CBDNavReader::QueryFilterInfo(FILTER_INFO* pInfo)
{
	CheckPointer(pInfo, E_POINTER);
	ValidateReadWritePtr(pInfo, sizeof(FILTER_INFO));

	wcscpy_s(pInfo->achName, BDNavReaderName);
	pInfo->pGraph = m_pGraph;
	if (m_pGraph) {
		m_pGraph->AddRef();
	}
	return S_OK;
}

STDMETHODIMP CBDNavReader::Stop()
{
	if (m_stream.ThreadExists()) {
		m_stream.CallWorker(CBDNavStream::CMD_STOP);
	}
	// BDMenu H6 (2026-12-10): the graph stops downstream-first, so the splitter has already set the
	// abort flag (OnStopping) and its demux thread is gone. Clear the flag here: the worker only
	// cleared it on CMD_RUN, which comes AFTER the splitter's demux thread restarts on the next
	// Pause/Run (the source is started last) -- that thread's first Read() then failed at once and
	// a stop -> play in navigation mode came back without a picture.
	m_stream.ClearAbort();
	return __super::Stop();
}

STDMETHODIMP CBDNavReader::Pause()
{
	// the splitter prerolls in paused state: keep the navigation stream flowing
	if (m_stream.ThreadExists()) {
		m_stream.CallWorker(CBDNavStream::CMD_RUN);
	}
	GetStreamTimeNow();
	return __super::Pause();
}

STDMETHODIMP CBDNavReader::Run(REFERENCE_TIME tStart)
{
	if (m_stream.ThreadExists()) {
		m_stream.CallWorker(CBDNavStream::CMD_RUN);
	}
	return __super::Run(tStart);
}

STDMETHODIMP CBDNavReader::Load(LPCOLESTR pszFileName, const AM_MEDIA_TYPE* pmt)
{
	auto& nav = CBDNavigator::Get();
	if (!pszFileName || !nav.IsOpen() || nav.GetMarkerPath().CompareNoCase(pszFileName) != 0) {
		BDNavLog(L"CBDNavReader::Load: no active navigation session for " + CString(pszFileName ? pszFileName : L"(null)"));
		return E_FAIL;
	}
	nav.BeginSegment();
	if (!nav.StartPlayback()) {
		return E_FAIL;
	}
	if (!m_stream.Start()) {
		BDNavLog(L"CBDNavReader::Load: navigation produced no data");
		return E_FAIL;
	}

	// virtual ...\BDMV\STREAM\<clip>.m2ts path: the MPEG splitter reads the clip info (stream types) next to it
	nav.SetReader(this);
	m_fn = nav.PrepareClipInfoPath();
	if (m_fn.IsEmpty()) {
		m_fn = pszFileName;
	}
	m_mt.majortype = MEDIATYPE_Stream;
	m_mt.subtype   = MEDIASUBTYPE_MPEG2_TRANSPORT;
	return S_OK;
}

STDMETHODIMP CBDNavReader::GetCurFile(LPOLESTR* ppszFileName, AM_MEDIA_TYPE* pmt)
{
	CheckPointer(ppszFileName, E_POINTER);

	const size_t nCount = m_fn.GetLength() + 1;
	*ppszFileName = (LPOLESTR)CoTaskMemAlloc(nCount * sizeof(WCHAR));
	CheckPointer(*ppszFileName, E_OUTOFMEMORY);
	wcscpy_s(*ppszFileName, nCount, m_fn);
	return S_OK;
}
