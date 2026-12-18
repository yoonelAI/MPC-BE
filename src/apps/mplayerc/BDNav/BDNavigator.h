/*
 * BDNavigator.h - Blu-ray navigation session (libbluray via bdnav.dll) for MPC-BE BDMenu
 * License: GPLv3 (same as MPC-BE)
 */

#pragma once

#include <vector>
#include <list>
#include <deque>
#include <map>
#include <atomic>
#include "BDNavLib.h"

// posted to the main window when the menu plane changed (coalesced)
#define WM_BDNAV_NOTIFY (WM_APP + 0x0B0D)

struct SubPicDesc;

// In navigation mode the video renderer gets a synchronous subpicture queue (no pre-rendering):
// the menu is drawn for exactly the frame that is presented -> no gaps after jumps, no lag.
extern bool g_bBDNavSubpicNoQueue;   // set by CMainFrame before the graph is built
extern bool g_bBDNavNoQueueApplied;  // set when a renderer was created with that setting
class CBDNavReader;

class CBDNavigator
{
public:
	static CBDNavigator& Get();

	// main thread
	bool Open(const CString& path, HWND hNotify, CString& err);
	void Close();
	bool IsOpen();
	const CString& GetMarkerPath() const { return m_strMarker; }
	const CString& GetDiscRoot() const   { return m_strRoot; }
	const CString& GetLabel() const      { return m_strLabel; }
	void NotifyHandled() { m_bNotifyPending = false; }
	// BDMenu diagnostic (2026-12-05, 纵横四海 missing-intro race): a snapshot of where the
	// navigation thread currently is, for logging alongside DirectShow graph build milestones
	// (which live in MainFrm.cpp, outside this class) to see how far ahead nav got while the
	// graph was still being built.
	CString DescribeNavPosition();

	struct Marker {
		uint64_t title90k;   // position in the title (playlist), 90 kHz
		uint64_t dur90k;     // playlist duration, 90 kHz
		int      playlist;
		uint32_t seq;        // marker sequence number
		uint32_t flags;      // kMark* (title kind when the data was read)
		CString  clipInfo;   // kMarkClipChange: clip info file of the clip that starts here
	};
	static const uint32_t kMarkInteractive = 0x01;   // interactive title: no seek bar
	static const uint32_t kMarkBDJ         = 0x02;
	static const uint32_t kMarkTopMenu     = 0x04;
	static const uint32_t kMarkMenuShow    = 0x08;   // BD-J menu appeared: show it when this data plays
	static const uint32_t kMarkClipChange  = 0x10;   // other streams from here on, the graph stays (splitter switches decoders)

	// source filter (graph / reader thread)
	bool StartPlayback();
	// 192-byte BD-TS packets; <0 = end. bFlush / markers apply to the position BEFORE the returned data.
	int  ReadTS(BYTE* out, int outcap, bool& bEvent, bool& bFlush, std::vector<Marker>& markers);
	void SetReader(CBDNavReader* pReader);
	void AddAnchor(REFERENCE_TIME rtStream, const Marker& m);

	// seek bar (main thread)
	REFERENCE_TIME GetStreamTime();
	// pts to pass into the input/menu-call functions below (bdnav_user_input/bdnav_mouse_select/
	// bdnav_menu_call), instead of -1 ("unknown"). -1 was found (2026-12-05) to be the direct cause of
	// every BD_OVERLAY_FLUSH / BD_ARGB_OVERLAY_FLUSH this triggers coming back with pts = -1: we were
	// the ones telling libbluray "I don't know what time it is" on every single call, not a library
	// limitation. bdnav_tell_time() is the library's own read of its current position (same value the
	// seek bar already trusts), guaranteed to be valid for it to accept, unlike bd_set_scr() with a
	// DirectShow-clock-derived value (confirmed rejected -- different coordinate base, "timestamp
	// before clip start" on every call).
	int64_t NowPts() { return m_nav ? (int64_t)CBDNavLib::Get().bdnav_tell_time(m_nav) : -1; }
	bool GetTitlePos(REFERENCE_TIME& pos, REFERENCE_TIME& dur);
	bool SeekTitle(REFERENCE_TIME pos);

	// chapters of the current playlist (title time); returns true if changed since 'gen'
	bool GetChapters(std::vector<REFERENCE_TIME>& chapters, uint32_t& gen);
	// audio stream selected by the disc (PID), consumed by the main thread; -1 = none
	int  TakeAudioPid() { return m_audioPid.exchange(-1); }
	// streams selected by the disc for the clip being played (PIDs), -1 = none / unknown
	int  GetDiscAudioPid();
	bool TakeSubtitleChange() { return m_bPgDirty.exchange(false); }
	int  GetDiscSubtitlePid(bool& bEnabled);
	// player -> disc: the user picked an audio / subtitle stream in the player (kind 0 audio, 1 PG).
	// pid <= 0 with kind 1 and !enable: subtitles off. Returns the libbluray result (1 = selected).
	int  SelectDiscStream(int kind, int pid, bool enable);
	void ClearReader(CBDNavReader* pReader);
	bool IsSegmentPlayedOut();
	int  SegmentRemainingMs();
	// navigation failed right at the start -> main thread reopens with the original playback
	static const WPARAM kNotifyFallback = 1;
	// the stream format changes (other video codec/resolution or new audio streams): the current
	// DirectShow graph plays out, then the main thread rebuilds it while the navigation keeps going
	static const WPARAM kNotifyRebuild = 2;
	static const int    kReadSegmentEnd = -2;
	static const WPARAM kNotifyDrained = 3;   // the last graph's data was read completely
	static const WPARAM kNotifyStreams = 4;   // the running graph switched to a clip with other streams: sync audio / subtitles
	// splitter thread: the clip change was applied (S_OK) or not (failure -> the graph is rebuilt)
	void OnClipChangeDone(HRESULT hr);
	// any thread: end the current graph now and build a new one at the read position (false: not possible)
	bool RequestRebuild(LPCWSTR why);
	// the graph was stopped / seeked: stream times of anchors etc. move by rtDelta
	void ShiftStreamTimes(REFERENCE_TIME rtDelta);
	// the disc navigation ended (read error / end of disc): a graph end of stream is real
	bool IsNavEnded() const { return m_bNavEnded; }
	// the running graph switched streams within the last 15 s (stall watchdog)
	bool RecentSoftSwitch() const { const DWORD t = m_dwSoftSwitchTick; return t && ::GetTickCount() - t < 15000; }
	void OnSegmentDrained() { if (m_hNotify) ::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, kNotifyDrained, 0); }
	// diagnostics: same purpose as GetStreamTime() but for the OTHER side of the read-ahead throttle's
	// comparison -- lets a "slow read" log line show whether delivered video time kept climbing through
	// the gap (buffer healthy, no visible effect) or stayed flat (the renderer actually ran out of new
	// frames -- a real, visible freeze). 0 when no reader is attached yet.
	// (defined in the .cpp, like GetStreamTime(), because this header only forward-declares CBDNavReader)
	REFERENCE_TIME GetDeliveredVideoTime();
	// diagnostics counterpart of GetDeliveredVideoTime(): unread bytes still sitting in the reader's
	// own buffer right now (0 if no reader / unknown).
	ULONGLONG GetUnreadBytes();
	// which playlist's data is actually on screen right now (the anchor in effect at the current
	// stream time), as opposed to m_playlist (the one the reader has reached, which runs ahead of
	// playback) -- -1 if not known yet (no anchor reached). m_csAnchor.
	// set by CChildView::OnPaint (via CMainFrame): whether the current BD-J loading-cover cycle has
	// already painted at least one real (non-cover) frame. Used instead of GetStreamTime() > 0 to
	// gate "hold the menu back until its data plays" for the very first menu that can appear while
	// an intro clip (e.g. a studio splash) is still playing: GetStreamTime() is the DirectShow clock
	// elapsed since Run(), which reads exactly 0 at that moment - the one time the guard matters most.
	void SetRealPaintSeen(bool v) { m_bRealPaintSeen = v; }
	bool IsRebuildPending() const { return m_bRebuildPending; }
	void BeginSegment();   // CBDNavReader::Load, before reading
	// writes BDMV\CLIPINF\<clip>.clpi of the clip being played into the temp folder and
	// returns the matching virtual ...\BDMV\STREAM\<clip>.m2ts path (lets the MPEG splitter read clip info)
	CString PrepareClipInfoPath();

	// BD-J
	bool IsBDJDisc() const { return m_bBDJDisc; }
	bool IsBDJTitle() const { return m_bBDJTitle; }
	DWORD GetStartWaitMs() const { return m_bBDJDisc ? 25000 : 3000; }   // first data for the graph (BD-J: JVM + Xlet start)
	// the menu changed but no presented frame has shown it yet (still picture / idle: no new video frames)
	bool IsRenderPending();
	// BD-J menus appear when the disc READS their position (ahead of playback): the overlay is held
	// back until the video reaches that point. Main thread: true when a held-back menu may be shown now.
	bool PollShowGate();
	// read-only, no side effect: true while a menu is being held back (PollShowGate() has not opened
	// the gate yet). Callers that would otherwise show the menu unconditionally (any other notification
	// arriving while the gate is engaged) must skip doing so and let the periodic PollShowGate() poll
	// release it at the right time instead.
	bool IsMenuHoldPending() { CAutoLock lock(&m_csPlane); return m_bShowGate; }
	// arrows / ENTER go to the disc (remote control) although no menu is shown: BD-J intros, warnings
	bool WantsRemoteKeys();
	// a user seek is waiting for the reader thread: read without the read-ahead limits until it is processed
	bool IsSeekWake() const { const DWORD t = m_dwSeekWake; return t && ::GetTickCount() - t < 3000; }

	// user input (main thread). Coordinates are relative to the video rectangle.
	bool IsMenuVisible();                 // libbluray IG plane has visible content
	void SetOverlayOn(bool on) { m_bOverlayOn = on; }
	bool IsOverlayOn() const { return m_bOverlayOn; }
	bool Mouse(int x, int y, int vw, int vh, bool bClick);
	void Key(uint32_t key);
	void MenuCall();   // top menu
	void Popup();      // pop-up menu (falls back to top menu if no pop-up)
	void FlushLibLog();

	// subpicture rendering (subpic queue thread)
	bool GetPlaneSize(SIZE& sz);
	// bBlend: something (subtitle) is already drawn in spd -> blend the menu over it
	bool RenderMenu(SubPicDesc& spd, RECT& bbox, bool bBlend = false);

private:
	CBDNavigator() = default;
	~CBDNavigator();

	static void OnNotifyStatic(void* ctx, int plane, int reason);
	void OnNotify(int plane, int reason);
	void HandleEvent(const BDNAV_EVENT& ev);
	void CheckAutoMenu();
	void CheckHoverHeartbeat();   // m_csNav held: periodic status while the mouse sits on an HDMV menu button
	void PostNotify();
	bool WriteMarker(CString& err);
	int  DetectRegion();
	void UserAction() { m_dwUserActionTick = ::GetTickCount(); m_bUserJumpPending = true; CancelSeekPending(); }
	void CancelSeekPending() { CAutoLock lock(&m_csAnchor); m_bSeekPending = false; }

	CCritSec   m_csNav;       // guards m_nav and all bdnav_* calls
	CCritSec   m_csPlane;     // guards the plane copy
	BDNAV*     m_nav = nullptr;
	HWND       m_hNotify = nullptr;
	std::atomic<bool> m_bNotifyPending{ false };
	std::atomic<bool> m_bFlushRequest{ false };
	std::atomic<bool> m_bOverlayOn{ false };

	CString    m_strRoot;
	CString    m_strLabel;
	CString    m_strMarker;
	CString    m_strTempDir;
	std::list<CString> m_tempFiles;
	bool       m_bPlaying = false;

	// IG plane copy (last non-empty content) + converted copy for the subpicture
	// (premultiplied, inverted alpha: ready to be copied row by row)
	std::vector<uint32_t> m_planeConv;
	std::vector<uint32_t> m_plane;
	int        m_planeW = 0, m_planeH = 0;
	RECT       m_planeBox = {};
	bool       m_planeVisible = false;
	DWORD      m_dwPlaneHideTick = 0;   // when the menu plane became empty (m_csPlane)
	bool       m_bPlaneSynced = false;   // m_plane/m_planeConv match the dll plane (partial updates allowed)
	bool       m_bBDJDisc = false;
	std::atomic<bool> m_bBDJTitle{ false };
	int        m_titleFlags = 0;
	bool       m_bLeftMenuTitle = false;   // the disc left an interactive (menu) title in this segment (m_csNav)
	int        m_keyInterest = -1;
	// diagnostics: current User Operation mask reported by the disc. -1 = not seen yet. Tracked (and
	// logged only on actual change, like m_keyInterest) because the "night manager" sub-menu clicks
	// that select=1/activate=1 but produce no visible effect are exactly what a disc-side
	// SELECT_BUTTON_MASK / ACTIVATE_BUTTON_MASK / SELECT_AND_ACTIVATE_MASK bit would explain.
	int        m_uoMask = -1;
	unsigned long long m_flushTotal = 0;   // m_total when the last user-jump flush was requested
	bool       m_bNaturalEnd = false;      // END_OF_TITLE before the next jump: the disc moved on by itself

	// show gate (under m_csPlane)
	bool       m_bShowGate = false;
	DWORD      m_dwGateTick = 0;
	// how long the emergency fallback (below) is allowed to wait before giving up on the normal
	// "picture reached the data" release and showing the menu anyway. Fixed at a few seconds this
	// used to fire LONG before a silent intro clip (tens of seconds of real playback behind where the
	// disc has already read to) had actually finished playing -- showing the menu stapled onto the
	// still-playing intro instead of onto the clip it belongs to. Scaled from how far the data was
	// ahead of the picture at the moment the gate was armed, so a short wait (normal BD-J/HDMV
	// read-ahead) still times out quickly if the picture genuinely never catches up (a real stall),
	// while a long one (silent intro with no audio clock yet) is given the realtime it actually needs.
	DWORD      m_dwGateTimeoutMs = 4000;
	REFERENCE_TIME m_rtShowAt = -1;
	std::atomic<bool> m_bShowMarkerReq{ false };
	bool       ShowGateOpen();                // m_csPlane held
	uint32_t   m_lastEvent = 0;            // suppress repeated END_OF_TITLE in the log
	uint32_t   m_planeVersion = 0;

	// navigation state (under m_csNav)
	unsigned long long m_total = 0;
	int        m_title = -1;
	int        m_playlist = -1;
	int        m_playitem = 0;
	uint64_t   m_playlistDur = 0;   // 90 kHz
	DWORD      m_titleTick = 0;
	unsigned long long m_titleBytes = 0;
	int        m_popupAvail = 0;
	bool       m_bMenuSeen = false;
	bool       m_bAutoMenuDone = false;
	// BDMenu (2026-12-06): the auto menu used to wait a flat 2.5 s, which KARA showed as a 2.6 s
	// delay before its pop-up (measured: TITLE 1 at 40.272 -> auto menu at 42.897, menu plane 13 ms
	// later, so the delay was pure timer). Fire early now and retry once if the disc ignores it.
	DWORD      m_dwAutoMenuTick = 0;
	bool       m_bAutoMenuRetry = false;
	int        m_lastMouseX = -1, m_lastMouseY = -1;
	// diagnostics: periodic status while the cursor sits still on an HDMV menu button with no click
	// (investigating "hovered for minutes, nothing happened" reports) -- logging only, no behavior change
	DWORD      m_dwLastHoverLogTick = 0;
	int        m_nHoverTraceBudget = 200;
	int        m_logBudget = 3000;
	size_t     m_libLogBudget = 4 * 1024 * 1024;
	DWORD      m_dwLibLogTick = 0;
	DWORD      m_dwUserActionTick = 0;
	bool       m_bAlignWarned = false;
	bool       m_bUserJumpPending = false;
	// set when an event that implies a disc-initiated jump (PLAYLIST/SEEK/PLAYITEM/TITLE/PLAYLIST_STOP)
	// was just queued; cleared once that jump is matched with its read-position jump (or once a read
	// completes with no event at all). Avoids double-counting the same jump as a second, event-less one.
	// (missing from this header since 11-26; ReadTS() used it for years without a declaration until a
	// header change finally forced a recompile of this translation unit and surfaced the C2065.)
	bool       m_bJumpEventPending = false;
	// graph segments (format changes)
	bool       m_bSegmentEnd = false;            // under m_csNav
	std::atomic<bool> m_bRealPaintSeen{ false };
	std::atomic<bool> m_bRebuildPending{ false };
	DWORD      m_dwLastFlushTick = 0;
	bool       m_bGraphSig = false;
	int        m_graphPG = 0;                       // PG streams of the clip the graph was built for
	bool       CheckFormatChange(CString& extra);   // m_csNav held; true = format change (log it)
	bool       m_bSoftSwitch = true;                // format changes without a new graph where possible
	std::atomic<bool> m_bRebuildRequest{ false };   // the splitter could not apply a clip change
	std::atomic<DWORD> m_dwSeekWake{ 0 };
	std::atomic<DWORD> m_dwSoftSwitchTick{ 0 };
	std::atomic<bool>  m_bNavEnded{ false };
	void       QueueBoundary();                 // m_csNav held: clip boundary / disc seek at the current read position
	CString    WriteClipInfoFile(const char* clip); // m_csNav held: temp copy of BDMV\CLIPINF\<clip>.clpi
	int        m_pgNumber = 0;                      // PG stream number selected by the disc (1..N, 0 = none)
	bool       m_pgEnabled = false;
	std::atomic<bool> m_bPgDirty{ false };
	CString    m_graphSigV, m_graphSigA;         // format the current graph was built for
	std::vector<BYTE> m_carry;                   // data of the new clip read together with the boundary event
	bool ClipSig(int playlist, int item, CString& v, CString& a);
	bool       m_bVerbose = false;
	// diagnostics: bdnav_dump.txt in the data folder -> the TS data of each graph segment is written to dump\seg_NN.m2ts
	FILE*      m_dumpFile = nullptr;
	int        m_dumpSeg = 0;
	unsigned long long m_dumpBytes = 0;
	void       DumpData(const BYTE* p, int n);
	void       DumpNewSegment();
	DWORD      m_dwPlayTick = 0;
	bool       m_bFallbackPosted = false;
	std::atomic<int> m_audioPid{ -1 };
	int        m_audioNumber = 0;
	std::vector<REFERENCE_TIME> m_chapters;   // under m_csAnchor: chapters of the playlist that is playing now
	uint32_t   m_chaptersGen = 0;
	int        m_chaptersPlaylist = -1;       // playlist m_chapters belong to
	std::atomic<int> m_segPlaylist{ -1 };      // playlist the current graph was built for (first data of the graph)
	std::map<int, std::vector<REFERENCE_TIME>> m_chapterCache;   // playlist -> chapters (read ahead)
	DWORD      m_dwJumpArmTick = 0;           // user title jump: also flush at the first new playlist (m_csNav)
	void UpdateChapters();                    // m_csNav held

	// crash protection: a disc that crashed the player is played the original way next time
	CString    m_strLockFile;
	static bool IsBlocked(const CString& root);
	static void CheckCrashLock();
	std::vector<Marker> m_pendingMarkers;   // under m_csNav
	void QueueMarker(uint32_t extraFlags = 0);

	// bd_close() can hang if the disc's own Java program does not exit (observed: the player froze
	// for good). It now runs on a worker thread with a timeout so Close() never blocks the UI for more
	// than kCloseTimeoutMs. If it is still running when a new disc opens, Open() waits for it again
	// (bounded) before starting a new BD-J session, to avoid two bd_close()/bd_open() calls overlapping.
	static const DWORD kCloseTimeoutMs = 5000;
	static const DWORD kPendingCloseWaitMs = 15000;
	HANDLE m_hPendingClose = nullptr;   // set only when a close timed out and kept running detached
	void CloseNavWithTimeout(BDNAV* nav);
	void WaitForPendingClose(LPCWSTR why);

	CCritSec   m_csReader;
	CBDNavReader* m_pReader = nullptr;

	struct Anchor {
		REFERENCE_TIME rt;      // stream time
		REFERENCE_TIME title;   // title time at rt
		REFERENCE_TIME dur;
		int            playlist;
		uint32_t       seq;
		uint32_t       flags;
	};
	uint32_t   m_markerSeq = 0;            // under m_csNav
	// user seek in progress: show the target position until its data plays
	bool           m_bSeekPending = false;  // under m_csAnchor
	uint32_t       m_seekSeq = 0;
	REFERENCE_TIME m_seekPos = 0;
	DWORD          m_seekTick = 0;
	// BDMenu D-11 (2026-12-08): the seek bar of a BD-J title is hidden while the disc's overlay is up
	// (BD-J menu screens). A feature whose bar has already been on screen -- for 30 s, or the user moved
	// through it with the bar -- keeps the bar when the disc draws its own OSD over it (Poor Things shows
	// a timeline for ~5 s after every jump). All under m_csAnchor.
	int            m_barPlaylist = -1;      // playlist whose bar is / was last on screen
	DWORD          m_dwBarSince = 0;        // start of the current uninterrupted showing (0 = hidden)
	bool           m_bBarEstablished = false;
	bool           m_bBarOverOsd = false;   // diagnostics: log once per OSD appearance
	CCritSec   m_csAnchor;
	std::deque<Anchor> m_anchors;

	// UI thread waiting for m_csNav: the reader thread yields (no starvation of mouse/keys)
	std::atomic<int> m_uiWaiting{ 0 };
	struct CUILock {
		CBDNavigator& n;
		CUILock(CBDNavigator& nav) : n(nav) { n.m_uiWaiting++; n.m_csNav.Lock(); }
		~CUILock() { n.m_csNav.Unlock(); n.m_uiWaiting--; }
	};

	// latency trace
	DWORD      m_dwInputTick = 0;
	DWORD      m_dwPlaneTick = 0;
	uint32_t   m_lastRenderedVersion = 0;
	int        m_traceBudget = 300;
	DWORD      m_dwLastReadTick = 0;      // under m_csNav: wall clock of the previous ReadTS call (disc I/O latency)
	int        m_nSlowReadBudget = 200;

	// diagnostics (投夜班经理 submenu-unresponsive investigation): every IG plane update while the
	// menu is already visible (SET_BUTTON_PAGE-style page switches don't re-trigger the "appears"
	// log), and every click rejected before it even reaches bdnav_mouse_select (out-of-plane-bounds
	// or a mouse-move dedupe) -- both currently invisible in the log. Logging only, no behavior change.
	int        m_nPlaneUpdateTraceBudget = 300;
	int        m_nClickTraceBudget = 300;
	int        m_lastHoverHit = -2;   // -2 = not sampled yet; tracks bdnav_mouse_select() result to log only transitions
	int        m_nHoverTransitionTraceBudget = 300;
	// diagnostics: a short window of "show me every event, even the normally-silenced ones (IDLE /
	// UO_MASK_CHANGED), right after an activated click" -- separate from m_logBudget so it is not
	// starved by whatever else is going on, and does not itself flood the log outside that window.
	// Mouse() arms it on a successful activate; HandleEvent() (reader thread) consumes it; a plain
	// int is good enough here (worst case we log one extra/one fewer event at the boundary).
	std::atomic<int> m_nPostClickEventBudget{ 0 };
};
