/*
 * BDNavigator.cpp - Blu-ray navigation session (libbluray via bdnav.dll) for MPC-BE BDMenu
 * License: GPLv3 (same as MPC-BE)
 */

#include "stdafx.h"
#include <memory>
#include "BDNavigator.h"
#include "SubPic/ISubPic.h"
#include "BDNavReader.h"

static const uint64_t kLongTitle90k   = 10ull * 60 * 90000;   // >= 10 min: treat as main feature
// BDMenu (2026-12-06): was 2500 ms. KARA's pop-up is authored to appear with the feature, so a flat
// 2.5 s read as a defect. Note the timer was NOT the whole delay -- see kAutoMenuBytes below, which
// is what actually gated the request (2.62 s of reading at ~3.05 MB/s). 500 ms is enough for the IG
// plane to exist; if the disc ignores the request that early, kAutoMenuRetryDelay below fires one
// more attempt, so the worst case is exactly the old behaviour.
static const DWORD    kAutoMenuDelay  = 500;                  // ms of playback before auto menu
static const DWORD    kAutoMenuRetryDelay = 2000;             // ms after the first request: retry once
// BDMenu (2026-12-06): was 8 MB, inherited from the 2026-11-24 design ("the disc is really playing
// the feature"). Measured on KARA 23:49: TITLE 1 at read 36.9 MB, request at 44.9 MB -- exactly
// +8.0 MB, and that took 2.622 s, so the 500 ms timer above was never the binding constraint. 1 MB
// is reached in ~330 ms, which lets the timer decide; the retry covers a disc that seeks right after
// TITLE 1. Do not raise this without re-measuring TITLE 1 -> menu visible on KARA.
static const unsigned long long kAutoMenuBytes = 1ull * 1024 * 1024;
static const DWORD    kUserJumpWindow = 15000;                // ms after user input: jumps flush the buffer

bool g_bBDNavSubpicNoQueue  = false;
bool g_bBDNavNoQueueApplied = false;

CBDNavigator& CBDNavigator::Get()
{
	static CBDNavigator nav;
	return nav;
}

CBDNavigator::~CBDNavigator()
{
	// process exit: the dll may already be unloading, don't call into it
	m_nav = nullptr;
	if (!m_strLockFile.IsEmpty()) {
		::DeleteFileW(m_strLockFile);   // normal exit is not a crash
	}
}

static CString LockFilePath()  { return BDNavGetDataDir() + L"\\bdnav_session.lock"; }
static CString BlockFilePath() { return BDNavGetDataDir() + L"\\bdnav_blocklist.txt"; }

static CString ReadSmallFile(const CString& path)
{
	CString s;
	FILE* f = nullptr;
	if (_wfopen_s(&f, path, L"rb") == 0 && f) {
		char buf[16384] = {};
		const size_t n = fread(buf, 1, sizeof(buf) - 1, f);
		fclose(f);
		buf[n] = 0;
		s = BDNavUTF8ToW(buf[0] == '\xEF' ? buf + 3 : buf);
	}
	return s;
}

void CBDNavigator::CheckCrashLock()
{
	// a lock file left behind means the player did not exit normally while a disc was in navigation mode
	const CString lock = LockFilePath();
	if (!::PathFileExistsW(lock)) {
		return;
	}
	CString root = ReadSmallFile(lock);
	root.Trim();
	::DeleteFileW(lock);
	if (root.IsEmpty() || IsBlocked(root)) {
		return;
	}
	FILE* f = nullptr;
	if (_wfopen_s(&f, BlockFilePath(), L"ab") == 0 && f) {
		const CStringA line = BDNavWToUTF8(root) + "\r\n";
		fwrite(line.GetString(), 1, line.GetLength(), f);
		fclose(f);
	}
	BDNavLog(L"previous session did not end normally -> menus disabled for: " + root);
}

bool CBDNavigator::IsBlocked(const CString& root)
{
	const CString list = ReadSmallFile(BlockFilePath());
	int pos = 0;
	CString line = list.Tokenize(L"\r\n", pos);
	while (!line.IsEmpty()) {
		line.Trim();
		if (!line.IsEmpty() && line.CompareNoCase(root) == 0) {
			return true;
		}
		line = list.Tokenize(L"\r\n", pos);
	}
	return false;
}

static CString SanitizeFileName(CString s)
{
	static const WCHAR bad[] = L"\\/:*?\"<>|";
	for (int i = 0; i < s.GetLength(); i++) {
		if (s[i] < 32 || wcschr(bad, s[i])) {
			s.SetAt(i, L'_');
		}
	}
	s.Trim();
	s.TrimRight(L'.');
	if (s.GetLength() > 120) {
		s.Truncate(120);
	}
	return s;
}

// bd_close() (inside bdnav_close) can hang if the disc's own BD-J program does not exit on request
// (seen: destroyXlet() writing its config file). Running it on a worker thread with a timeout keeps
// Close() from blocking the UI thread indefinitely; the close keeps running detached if it is still
// stuck when the timeout elapses. Never TerminateThread it: it may be holding a libbluray/JNI lock,
// and killing it mid-call would corrupt that state instead of just leaking a thread.
namespace {
struct CloseJob {
	BDNAV* nav;
};

DWORD WINAPI CloseThreadProc(LPVOID p)
{
	std::unique_ptr<CloseJob> job(static_cast<CloseJob*>(p));
	CBDNavLib::Get().bdnav_close(job->nav);
	return 0;
}
}   // namespace

void CBDNavigator::WaitForPendingClose(LPCWSTR why)
{
	if (!m_hPendingClose) {
		return;
	}
	if (::WaitForSingleObject(m_hPendingClose, kPendingCloseWaitMs) == WAIT_OBJECT_0) {
		BDNavLog(L"previous bd_close() finished");
	} else {
		BDNavLog(CString(L"previous bd_close() is still stuck, proceeding without waiting for ") + why);
	}
	::CloseHandle(m_hPendingClose);   // only releases our handle to the thread, does not stop it
	m_hPendingClose = nullptr;
}

void CBDNavigator::CloseNavWithTimeout(BDNAV* nav)
{
	WaitForPendingClose(L"the previous disc's cleanup");   // don't run two bd_close() calls at once
	CloseJob* job = new CloseJob{ nav };
	HANDLE hThread = ::CreateThread(nullptr, 0, CloseThreadProc, job, 0, nullptr);
	if (!hThread) {
		BDNavLog(L"bd_close(): CreateThread failed, closing on this thread");
		CloseThreadProc(job);
		return;
	}
	if (::WaitForSingleObject(hThread, kCloseTimeoutMs) == WAIT_OBJECT_0) {
		::CloseHandle(hThread);
		return;
	}
	BDNavLog(L"bd_close() did not return within 5 s (disc cleanup stuck?) -> continuing without waiting");
	m_hPendingClose = hThread;   // Open() / the next Close() will wait for it again, bounded
}

static const WCHAR* EventName(uint32_t e)
{
	switch (e) {
	case BDNAV_EV_ERROR: return L"ERROR";
	case BDNAV_EV_READ_ERROR: return L"READ_ERROR";
	case BDNAV_EV_ENCRYPTED: return L"ENCRYPTED";
	case BDNAV_EV_ANGLE: return L"ANGLE";
	case BDNAV_EV_TITLE: return L"TITLE";
	case BDNAV_EV_PLAYLIST: return L"PLAYLIST";
	case BDNAV_EV_PLAYITEM: return L"PLAYITEM";
	case BDNAV_EV_CHAPTER: return L"CHAPTER";
	case BDNAV_EV_PLAYMARK: return L"PLAYMARK";
	case BDNAV_EV_END_OF_TITLE: return L"END_OF_TITLE";
	case BDNAV_EV_AUDIO_STREAM: return L"AUDIO_STREAM";
	case BDNAV_EV_IG_STREAM: return L"IG_STREAM";
	case BDNAV_EV_PG_TEXTST_STREAM: return L"PG_TEXTST_STREAM";
	case BDNAV_EV_PIP_PG_TEXTST_STREAM: return L"PIP_PG_TEXTST_STREAM";
	case BDNAV_EV_SECONDARY_AUDIO_STREAM: return L"SECONDARY_AUDIO_STREAM";
	case BDNAV_EV_SECONDARY_VIDEO_STREAM: return L"SECONDARY_VIDEO_STREAM";
	case BDNAV_EV_PG_TEXTST: return L"PG_TEXTST";
	case BDNAV_EV_PIP_PG_TEXTST: return L"PIP_PG_TEXTST";
	case BDNAV_EV_SECONDARY_AUDIO: return L"SECONDARY_AUDIO";
	case BDNAV_EV_SECONDARY_VIDEO: return L"SECONDARY_VIDEO";
	case BDNAV_EV_SECONDARY_VIDEO_SIZE: return L"SECONDARY_VIDEO_SIZE";
	case BDNAV_EV_PLAYLIST_STOP: return L"PLAYLIST_STOP";
	case BDNAV_EV_DISCONTINUITY: return L"DISCONTINUITY";
	case BDNAV_EV_SEEK: return L"SEEK";
	case BDNAV_EV_STILL: return L"STILL";
	case BDNAV_EV_STILL_TIME: return L"STILL_TIME";
	case BDNAV_EV_SOUND_EFFECT: return L"SOUND_EFFECT";
	case BDNAV_EV_IDLE: return L"IDLE";
	case BDNAV_EV_POPUP: return L"POPUP";
	case BDNAV_EV_MENU: return L"MENU";
	case BDNAV_EV_STEREOSCOPIC_STATUS: return L"STEREOSCOPIC_STATUS";
	case BDNAV_EV_KEY_INTEREST_TABLE: return L"KEY_INTEREST_TABLE";
	case BDNAV_EV_UO_MASK_CHANGED: return L"UO_MASK_CHANGED";
	default: return L"?";
	}
}

// BDMenu D-9 (2026-12-08): tells the MPC Audio Renderer that Blu-ray navigation is playing, so it may
// pin its shared-mode output to the device mix format (see g_bMpcAudioRendererNavActive in
// MpcAudioRenderer.cpp). Cleared in Close() and on the navigation-fallback path so ordinary file
// playback never sees the pinned behaviour.
extern bool g_bMpcAudioRendererNavActive;

bool CBDNavigator::Open(const CString& path, HWND hNotify, CString& err)
{
	Close();

	auto& lib = CBDNavLib::Get();
	if (!lib.Load()) {
		err = lib.GetError();
		return false;
	}

	m_bVerbose = BDNavIsVerbose();
	m_bSoftSwitch = !::PathFileExistsW(BDNavGetDataDir() + L"\\bdnav_nosoftswitch.txt");   // diagnostics: always rebuild
	m_bRebuildRequest = false;
	lib.bdnav_set_debug(m_bVerbose ? 2 : 0);

	const CString root = BDNavGetDiscRoot(path);
	CheckCrashLock();
	if (IsBlocked(root)) {
		err = L"disabled for this disc after a crash (delete bdnav_blocklist.txt to retry)";
		return false;
	}
	char buf[2048] = {};
	// BD-J: bundled JRE + libbluray jar next to the exe (bdj\jre, bdj\libbluray-j2se-*.jar)
	BDNAV_CONFIG cfg = {};
	cfg.size = sizeof(cfg);
	const CString bdjDir = BDNavGetExeDir() + L"\\bdj";
	const CString jre = bdjDir + L"\\jre";
	const CString jar = bdjDir + L"\\libbluray-j2se-1.5.1.jar";
	const bool bHaveJava = ::PathFileExistsW(jre + L"\\bin\\server\\jvm.dll") && ::PathFileExistsW(jar);
	const CStringA jre8 = BDNavWToUTF8(jre), jar8 = BDNavWToUTF8(jar), store8 = BDNavWToUTF8(BDNavGetDataDir() + L"\\bdj_storage");
	if (bHaveJava) {
		cfg.java_home = jre8;
		cfg.bdj_jar = jar8;
		cfg.storage_dir = store8;
	}
	cfg.menu_lang = "chi";
	cfg.pg_lang = "chi";
	// a disc we just left may still be shutting down its BD-J program on the worker thread (CloseNavWithTimeout);
	// wait for it before starting another JVM/libbluray session to avoid the two overlapping
	WaitForPendingClose(L"starting a new session");
	BDNAV* nav = lib.bdnav_open_ex(BDNavWToUTF8(root), &cfg, buf, sizeof(buf));
	if (!nav) {
		err = L"libbluray cannot open the disc: " + BDNavUTF8ToW(buf);
		return false;
	}

	BDNAV_DISC_INFO di = {};
	lib.bdnav_get_disc_info(nav, &di);

	CString reason;
	if (!di.bluray_detected) {
		reason = L"not a Blu-ray disc";
	} else if (di.aacs_detected && !di.aacs_handled) {
		reason = L"AACS encrypted";
	} else if (di.bdplus_detected && !di.bdplus_handled) {
		reason = L"BD+ protected";
	} else if (di.no_menu_support || (!di.first_play_supported && !di.top_menu_supported)) {
		reason = L"no HDMV navigation";
	} else if ((di.num_bdj_titles > 0 || di.bdj_detected) && !bHaveJava) {
		reason = L"BD-J disc, bundled Java missing (bdj\\jre, bdj\\libbluray-j2se-1.5.1.jar)";
	} else if ((di.num_bdj_titles > 0 || di.bdj_detected) && !di.bdj_handled) {
		reason = L"BD-J disc, Java not usable";
	}
	if (!reason.IsEmpty()) {
		lib.bdnav_close(nav);
		err = reason;
		return false;
	}

	{
		CAutoLock lock(&m_csNav);
		m_nav = nav;
		m_hNotify = hNotify;
		m_strRoot = root;
		m_strLabel = BDNavUTF8ToW(di.disc_name);
		if (m_strLabel.IsEmpty()) {
			m_strLabel = BDNavUTF8ToW(di.udf_volume_id);
		}
		if (m_strLabel.IsEmpty()) {
			CString t(root);
			t.TrimRight(L'\\');
			m_strLabel = t.Mid(t.ReverseFind(L'\\') + 1);
			if (m_strLabel.GetLength() > 4 && m_strLabel.Right(4).CompareNoCase(L".iso") == 0) {
				m_strLabel.Truncate(m_strLabel.GetLength() - 4);
			}
		}
		m_bPlaying = false;
		m_total = 0;
		m_title = -1;
		m_playlist = -1;
		m_playitem = 0;
		m_playlistDur = 0;
		m_titleTick = 0;
		m_titleBytes = 0;
		m_popupAvail = 0;
		m_bMenuSeen = false;
		m_bAutoMenuDone = false;
		m_lastMouseX = m_lastMouseY = -1;
		m_lastHoverHit = -2;   // a stale hit value from the previous disc must not look like a transition
		m_logBudget = 3000;
		m_libLogBudget = 4 * 1024 * 1024;
		m_dwLibLogTick = ::GetTickCount();
		m_dwUserActionTick = 0;
		// a leftover tick from the PREVIOUS disc's last mouse move/key made a brand-new disc's very
		// first automatic menu look "prompted by recent input" (bUnprompted false in OnNotify's
		// held-back check) and skip the hold-back it needed -- this is what showed A Chinese Ghost
		// Story II's menu button immediately while ACGS I (opened with no such stale value) correctly
		// held back.
		m_dwInputTick = 0;
		m_bAlignWarned = false;
		m_bUserJumpPending = false;
		m_bJumpEventPending = false;
		m_pendingMarkers.clear();
		m_bFallbackPosted = false;

		m_audioNumber = 0;
		m_bSegmentEnd = false;
		m_bGraphSig = false;
		m_carry.clear();
		m_pgNumber = 0;
		m_pgEnabled = false;
		m_bBDJDisc = di.num_bdj_titles > 0 || di.bdj_detected;
		m_bBDJTitle = false;
		m_titleFlags = 0;
		m_keyInterest = -1;
		m_uoMask = -1;
	}
	m_bPgDirty = false;
	m_bRebuildPending = false;
	m_bRealPaintSeen = false;   // the new disc's loading-cover cycle has not painted a real frame yet
	m_audioPid = -1;
	{

		m_anchors.clear();
		m_bSeekPending = false;
		m_barPlaylist = -1;
		m_dwBarSince = 0;
		m_bBarEstablished = false;
		m_bBarOverOsd = false;
		m_chapters.clear();
		m_chapterCache.clear();
		m_chaptersPlaylist = -1;
		m_chaptersGen++;
	}
	{
		CAutoLock lock(&m_csPlane);
		m_plane.clear();
		m_planeW = m_planeH = 0;
		m_planeVisible = false;
		m_bPlaneSynced = false;
		m_planeVersion = 0;
	}
	m_bNotifyPending = false;
	m_bFlushRequest = false;
	m_bOverlayOn = false;

	const int region = DetectRegion();
	lib.bdnav_set_player(nav, region, "chi", nullptr, "chi");
	lib.bdnav_set_notify(nav, &CBDNavigator::OnNotifyStatic, this);

	if (!WriteMarker(err)) {
		Close();
		return false;
	}

	CString msg;
	{
		OSVERSIONINFOEXW osv = { sizeof(osv) };
		typedef LONG(WINAPI* RtlGetVersionFn)(OSVERSIONINFOEXW*);
		if (auto fn = (RtlGetVersionFn)::GetProcAddress(::GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")) {
			fn(&osv);
		}
		msg.Format(L"---- MPC-BE BDMenu %s | %s | Windows %u.%u.%u",
			BDNavPlayerVersion().GetString(), BDNavUTF8ToW(lib.bdnav_lib_version()).GetString(),
			osv.dwMajorVersion, osv.dwMinorVersion, osv.dwBuildNumber);
		BDNavLog(msg);
	}
	msg.Format(L"Navigation mode: \"%s\" titles=%d HDMV=%d BD-J=%d%s region=%d | %s",
		m_strLabel.GetString(), di.num_titles, di.num_hdmv_titles, di.num_bdj_titles,
		m_bBDJDisc ? L" (bundled Java 17)" : L"", region, root.GetString());
	BDNavLog(msg);
	FlushLibLog();

	m_strLockFile = LockFilePath();
	FILE* f = nullptr;
	if (_wfopen_s(&f, m_strLockFile, L"wb") == 0 && f) {
		const CStringA u8 = BDNavWToUTF8(root);
		fwrite(u8.GetString(), 1, u8.GetLength(), f);
		fclose(f);
	}
	// BDMenu D-9: from here on the graph is fed by Blu-ray navigation (see the extern above)
	g_bMpcAudioRendererNavActive = true;
	return true;
}

int CBDNavigator::DetectRegion()
{
	// AnyDVD writes "region=N" into disc.inf; default region A
	auto& lib = CBDNavLib::Get();
	char buf[4096] = {};
	int n = lib.bdnav_read_file(m_nav, "disc.inf", (uint8_t*)buf, sizeof(buf) - 1);
	if (n > 0) {
		buf[n] = 0;
		const char* p = strstr(buf, "region=");
		if (p) {
			const int r = atoi(p + 7);
			switch (r) {
			case 1: return 1;   // A
			case 2: return 2;   // B
			case 3:
			case 4: return 4;   // C
			default: break;
			}
		}
	}
	return 1;
}

bool CBDNavigator::WriteMarker(CString& err)
{
	WCHAR tmp[MAX_PATH] = {};
	::GetTempPathW(MAX_PATH, tmp);
	CString dir = CString(tmp) + L"MPC-BE-BDMenu";
	::CreateDirectoryW(dir, nullptr);

	CString name = SanitizeFileName(m_strLabel);
	if (name.IsEmpty()) {
		name = L"Blu-ray";
	}
	m_strTempDir = dir + L"\\" + name;
	::CreateDirectoryW(m_strTempDir, nullptr);
	m_strMarker = dir + L"\\" + name + L".bdnav";

	FILE* f = nullptr;
	if (_wfopen_s(&f, m_strMarker, L"wb") != 0 || !f) {
		err = L"cannot write " + m_strMarker;
		return false;
	}
	const CStringA content = CStringA("BDNAV-MPC1\r\n") + BDNavWToUTF8(m_strRoot) + "\r\n";
	fwrite(content.GetString(), 1, content.GetLength(), f);
	fclose(f);
	return true;
}

CString CBDNavigator::PrepareClipInfoPath()
{
	CAutoLock lock(&m_csNav);
	if (!m_nav || m_playlist < 0 || m_strTempDir.IsEmpty()) {
		return L"";
	}
	auto& lib = CBDNavLib::Get();

	char clip[16] = {};
	char desc[1024] = {};
	if (!lib.bdnav_get_clip_info(m_nav, (uint32_t)m_playlist, (uint32_t)m_playitem, clip, sizeof(clip), desc, sizeof(desc)) || !clip[0]) {
		BDNavLog(L"clip info: not available");
		return L"";
	}
	const CString clipW = BDNavUTF8ToW(clip);
	CString m;
	m.Format(L"graph built for clip %s (%05d.mpls item %d): %s", clipW.GetString(), m_playlist, m_playitem, BDNavUTF8ToW(desc).GetString());
	m_segPlaylist = m_playlist;
	BDNavLog(m);
	m_bGraphSig = ClipSig(m_playlist, m_playitem, m_graphSigV, m_graphSigA);
	{
		const char* pg = strstr(desc, " PG:");
		m_graphPG = pg ? atoi(pg + 4) : 0;
	}

	if (WriteClipInfoFile(clip).IsEmpty()) {
		return L"";
	}
	return m_strTempDir + L"\\BDMV\\STREAM\\" + clipW + L".m2ts";
}

void CBDNavigator::Close()
{
	g_bMpcAudioRendererNavActive = false;   // BDMenu D-9: back to the untouched renderer path
	BDNAV* nav = nullptr;
	{
		CAutoLock lock(&m_csNav);
		nav = m_nav;
		m_nav = nullptr;
		m_bPlaying = false;
	}
	if (nav) {
		auto& lib = CBDNavLib::Get();
		lib.bdnav_set_notify(nav, nullptr, nullptr);
		CloseNavWithTimeout(nav);
		{
			CAutoLock lock(&m_csNav);
			if (m_dumpFile) {
				fclose(m_dumpFile);
				m_dumpFile = nullptr;
			}
			m_dumpSeg = 0;
			m_dumpBytes = 0;
		}
		FlushLibLog();
		BDNavLog(L"Navigation closed");
	}
	{
		CAutoLock lock(&m_csPlane);
		m_plane.clear();
		m_plane.shrink_to_fit();
		m_planeW = m_planeH = 0;
		m_planeVisible = false;
		m_bPlaneSynced = false;
	}
	m_bOverlayOn = false;
	if (!m_strMarker.IsEmpty()) {
		::DeleteFileW(m_strMarker);
		m_strMarker.Empty();
	}
	if (!m_strLockFile.IsEmpty()) {
		::DeleteFileW(m_strLockFile);
		m_strLockFile.Empty();
	}
	for (const auto& fn : m_tempFiles) {
		::DeleteFileW(fn);
	}
	m_tempFiles.clear();
	if (!m_strTempDir.IsEmpty()) {
		::RemoveDirectoryW(m_strTempDir + L"\\BDMV\\CLIPINF");
		::RemoveDirectoryW(m_strTempDir + L"\\BDMV\\STREAM");
		::RemoveDirectoryW(m_strTempDir + L"\\BDMV");
		::RemoveDirectoryW(m_strTempDir);
		m_strTempDir.Empty();
	}
	m_bNotifyPending = false;
}

bool CBDNavigator::IsOpen()
{
	CAutoLock lock(&m_csNav);
	return m_nav != nullptr;
}

CString CBDNavigator::DescribeNavPosition()
{
	// BDMenu diagnostic (2026-12-05, 纵横四海 missing-intro race): snapshot only, no behavior change.
	CAutoLock lock(&m_csNav);
	if (!m_nav) {
		return L"nav closed";
	}
	CString s;
	s.Format(L"title=%d playlist=%d playitem=%d pos=%.3fs",
		m_title, m_playlist, m_playitem,
		CBDNavLib::Get().bdnav_tell_time(m_nav) / 90000.0);
	return s;
}

void CBDNavigator::FlushLibLog()
{
	CBDNavLib& lib = CBDNavLib::Get();
	if (!lib.IsLoaded() || !m_libLogBudget) {
		return;
	}
	m_dwLibLogTick = ::GetTickCount();
	std::vector<char> buf(65536);
	const int n = lib.bdnav_get_log(buf.data(), (int)buf.size(), 1);
	if (n > 0) {
		size_t len = std::min<size_t>((size_t)n, m_libLogBudget);
		m_libLogBudget -= len;
		BDNavLogRaw(buf.data(), len);
		if (!m_libLogBudget) {
			BDNavLog(L"(libbluray log limit reached)");
		}
	}
}

bool CBDNavigator::StartPlayback()
{
	CAutoLock lock(&m_csNav);
	if (!m_nav) {
		return false;
	}
	if (m_bPlaying) {
		return true;
	}
	if (!CBDNavLib::Get().bdnav_play(m_nav)) {
		BDNavLog(L"bd_play() failed");
		FlushLibLog();
		return false;
	}
	m_bPlaying = true;
	m_dwPlayTick = ::GetTickCount();
	BDNavLog(L"bd_play() OK, First Play started");
	return true;
}

int CBDNavigator::ReadTS(BYTE* out, int outcap, bool& bEvent, bool& bFlush, std::vector<Marker>& markers)
{
	bEvent = false;
	bFlush = false;
	for (int i = 0; m_uiWaiting > 0 && i < 200; i++) {
		Sleep(1);
	}
	CAutoLock lock(&m_csNav);
	if (!m_nav || !m_bPlaying) {
		return -1;
	}

	if (m_bRebuildRequest.exchange(false) && !m_bSegmentEnd) {
		// the splitter could not switch to the new clip: new graph from the current position
		m_bSegmentEnd = true;
		m_bRebuildPending = true;
		QueueMarker();
		if (m_hNotify) {
			::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, kNotifyRebuild, 1);
		}
	}

	if (m_bSegmentEnd) {
		bFlush = m_bFlushRequest.exchange(false);
		return kReadSegmentEnd;
	}

	const int want = (outcap / 6144) * 6144;
	if (want <= 0) {
		return 0;
	}

	if (!m_carry.empty() && (int)m_carry.size() <= outcap) {
		// first data of this graph segment (read together with the boundary event)
		const int n = (int)m_carry.size();
		memcpy(out, m_carry.data(), n);
		m_carry.clear();
		DumpData(out, n);
		bFlush = m_bFlushRequest.exchange(false);
		if (!m_pendingMarkers.empty()) {
			markers.insert(markers.end(), m_pendingMarkers.begin(), m_pendingMarkers.end());
			m_pendingMarkers.clear();
		}
		m_total += (unsigned)n;
		return n;
	}

	// BDMenu (2026-12-04, REVERTED 2026-12-05): tried calling bdnav_set_scr() here on every single
	// read to feed libbluray our playback clock, hoping it would let BD_OVERLAY_FLUSH/BD_ARGB_OVERLAY_FLUSH
	// report a real pts instead of -1. Confirmed by the library's own debug log that every single call
	// was rejected ("timestamp before clip start") -- its internal clock register apparently never
	// initialises in this read-ahead/navigation mode, regardless of what we feed it; this is a
	// libbluray-internal limitation, not something fixable from this side (see HANDOVER.md). Worse:
	// calling it here, in the hot read loop (many times per second), turned every one of those
	// guaranteed-to-fail calls into an extra library-internal debug log write under a global lock --
	// confirmed in logs to coincide exactly with a user-visible freeze right as a clip switch/menu
	// appearance (when this loop is already running hot). Removed; NowPts() is kept for the sparse,
	// infrequent call sites (mouse/key/menu-call) where this cost does not apply, even though the pts
	// they pass is equally rejected there -- those are inert, not harmful.

	BDNAV_EVENT ev = {};
	if (m_bShowMarkerReq.exchange(false)) {
		QueueMarker(kMarkMenuShow);   // stream time of the data read when the BD-J menu appeared
	}
	const DWORD dwReadStart = ::GetTickCount();
	if (m_dwLastReadTick && m_nSlowReadBudget > 0) {
		const DWORD gap = dwReadStart - m_dwLastReadTick;
		if (gap > 150) {
			m_nSlowReadBudget--;
			// diagnostics: delivered video time alongside the read gap -- if it kept climbing through
			// the gap, the renderer still had buffered frames (no visible effect); if it stayed flat,
			// playback genuinely froze on screen for that long (a real, visible stall).
			CString m;
			m.Format(L"disc I/O: %u ms since the previous read (possible seek stall), title time %.1f s, read %.1f MB, video delivered to %.1f s",
				gap, CBDNavLib::Get().bdnav_tell_time(m_nav) / 90000.0, m_total / 1048576.0, GetDeliveredVideoTime() / 1e7);
			BDNavLog(m);
		}
	}
	uint32_t rflags = 0;
	const int r = CBDNavLib::Get().bdnav_read_ex(m_nav, out, want, &ev, &rflags);
	{
		const DWORD dwReadMs = ::GetTickCount() - dwReadStart;
		if (dwReadMs > 150 && m_nSlowReadBudget > 0) {
			m_nSlowReadBudget--;
			CString m;
			m.Format(L"disc I/O: bdnav_read_ex() took %u ms (possible seek stall), title time %.1f s, read %.1f MB, video delivered to %.1f s",
				dwReadMs, CBDNavLib::Get().bdnav_tell_time(m_nav) / 90000.0, m_total / 1048576.0, GetDeliveredVideoTime() / 1e7);
			BDNavLog(m);
		}
		m_dwLastReadTick = ::GetTickCount();
	}
	if ((rflags & BDNAV_READ_POS_JUMP) && m_bJumpEventPending) {
		m_bJumpEventPending = false;   // the jump was announced by an event (marker already queued)
		rflags &= ~BDNAV_READ_POS_JUMP;
	} else if (r > 0 && ev.event == BDNAV_EV_NONE) {
		m_bJumpEventPending = false;
	}
	if ((rflags & BDNAV_READ_POS_JUMP) && ev.event == BDNAV_EV_NONE && m_bBDJDisc) {
		// BD-J moved the playback position without telling us: new time anchor for the progress bar
		QueueMarker();
		QueueBoundary();
		if (m_bVerbose && m_logBudget > 0) {
			m_logBudget--;
			BDNavLog(L"read position jumped without an event (BD-J) -> new time anchor");
		}
	}
	if (ev.event != BDNAV_EV_NONE) {
		// idle (BD-J menu without a playlist) / still picture: no data, the reader thread waits a bit
		bEvent = ev.event != BDNAV_EV_IDLE && ev.event != BDNAV_EV_STILL_TIME && ev.event != BDNAV_EV_END_OF_TITLE;
		HandleEvent(ev);
		if (ev.event == BDNAV_EV_ENCRYPTED) {
			return -1;
		}
		if (ev.event == BDNAV_EV_PLAYLIST && !m_bSegmentEnd) {
			m_bLeftMenuTitle = false;   // same format: the graph continues, nothing to drop
		}
		if (m_bSegmentEnd) {
			// the data returned with the boundary event belongs to the new clip
			if (r > 0) {
				m_carry.assign(out, out + r);
			}
			bFlush = m_bFlushRequest.exchange(false);
			m_bRebuildPending = true;
			// a user jump (menu button, top menu) into another format: the old data is obsolete -> rebuild now
			// (by bytes, not time: the disc reads far ahead, e.g. Odyssey PLAY -> 21 s of warnings read in 0.2 s)
			const bool bNow = bFlush || m_bLeftMenuTitle || (m_dwLastFlushTick && ::GetTickCount() - m_dwLastFlushTick < 3000
				&& m_total - m_flushTotal < 1024 * 1024);
			if (m_bLeftMenuTitle && !bFlush) {
				BDNavLog(L"stream: the menu title was left -> new graph now (buffered menu data dropped)");
			}
			m_bLeftMenuTitle = false;
			if (m_hNotify) {
				::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, kNotifyRebuild, bNow ? 1 : 0);
			}
			return kReadSegmentEnd;
		}
	}
	if (r < 0) {
		BDNavLog(L"bd_read() error, end of navigation");
		m_bNavEnded = true;
		FlushLibLog();
		if (!m_bMenuSeen && !m_bFallbackPosted && ::GetTickCount() - m_dwPlayTick < 20000 && m_hNotify) {
			m_bFallbackPosted = true;
			BDNavLog(L"navigation failed at the start -> original playback");
			// BDMenu D-9: navigation is being abandoned, so the renderer must return to its normal
			// path before the plain-video playback starts
			g_bMpcAudioRendererNavActive = false;
			::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, kNotifyFallback, 0);
		}
		return -1;
	}
	bFlush = m_bFlushRequest.exchange(false);
	if (bFlush) {
		m_dwSeekWake = 0;   // the seek reached the reader: normal read-ahead limits again
	}
	if (!m_pendingMarkers.empty()) {
		markers.insert(markers.end(), m_pendingMarkers.begin(), m_pendingMarkers.end());
		m_pendingMarkers.clear();
	}

	if ((r % 192) && !m_bAlignWarned) {
		m_bAlignWarned = true;
		CString m;
		m.Format(L"warning: bd_read returned %d bytes (not a multiple of 192)", r);
		BDNavLog(m);
	}
	m_total += (unsigned)r;
	DumpData(out, r);

	CheckAutoMenu();
	CheckHoverHeartbeat();

	if (::GetTickCount() - m_dwLibLogTick > 1000) {
		FlushLibLog();
	}
	return r;
}

void CBDNavigator::HandleEvent(const BDNAV_EVENT& ev)
{
	auto& lib = CBDNavLib::Get();
	CString extra;
	bool bJump = false;
	bool bLog = m_bVerbose;

	switch (ev.event) {
	case BDNAV_EV_TITLE: {
		if ((m_titleFlags & BDNAV_TITLE_INTERACTIVE) && m_title != (int)ev.param && !m_bNaturalEnd) {
			// leaving the menu (e.g. PLAY): the buffered menu background loop is not needed any more
			m_bLeftMenuTitle = true;
		}
		m_title = (int)ev.param;
		m_titleTick = ::GetTickCount();
		m_titleBytes = m_total;
		bJump = true;
		const int kind = lib.bdnav_get_title_kind(m_nav, ev.param);
		m_titleFlags = kind > 0 ? kind : 0;
		m_bBDJTitle = kind >= 0 && (kind & BDNAV_TITLE_BDJ);
		extra.Format(L" (%s%s)", m_bBDJTitle ? L"BD-J" : L"HDMV", (m_titleFlags & BDNAV_TITLE_INTERACTIVE) ? L", interactive" : L"");
		break;
	}
	case BDNAV_EV_KEY_INTEREST_TABLE:
		if ((int)ev.param != m_keyInterest) {
			m_keyInterest = (int)ev.param;
			bLog = true;
		}
		break;
	case BDNAV_EV_UO_MASK_CHANGED:
		if ((int)ev.param != m_uoMask) {
			m_uoMask = (int)ev.param;
			bLog = true;
			// decode exactly the three bits that would explain "select=1/activate=1 logged but
			// nothing happens" -- BLURAY_UO_SELECT_BUTTON_MASK / ACTIVATE_BUTTON_MASK / SELECT_AND_ACTIVATE_MASK
			CString masked;
			if (ev.param & 0x10000) { masked += L"select "; }
			if (ev.param & 0x20000) { masked += L"activate "; }
			if (ev.param & 0x40000) { masked += L"select-and-activate "; }
			if (!masked.IsEmpty()) {
				extra.Format(L" (disc now masks: %s-- clicks may be silently rejected)", masked.GetString());
			}
		}
		break;
	case BDNAV_EV_PLAYLIST: {
		m_playlist = (int)ev.param;
		m_playitem = 0;
		BDNAV_TITLE_INFO ti = {};
		m_playlistDur = lib.bdnav_get_playlist_info(m_nav, ev.param, &ti) ? ti.duration : 0;
		extra.Format(L" %05u.mpls (%.1f s, %u chapters)", ev.param, m_playlistDur / 90000.0, ti.chapter_count);
		bJump = true;
		UpdateChapters();
		if (CheckFormatChange(extra)) {
			bLog = true;
		}
		m_bPgDirty = true;   // stream numbers map to other PIDs in the new playlist
		break;
	}
	case BDNAV_EV_PG_TEXTST:
		m_pgEnabled = ev.param != 0;
		m_bPgDirty = true;
		PostNotify();
		bLog = true;
		break;
	case BDNAV_EV_PG_TEXTST_STREAM:
		m_pgNumber = (ev.param >= 1 && ev.param < 0xFFF) ? (int)ev.param : 0;
		m_bPgDirty = true;
		PostNotify();
		bLog = true;
		break;
	case BDNAV_EV_AUDIO_STREAM:
		if (ev.param >= 1 && ev.param < 0xFF && m_playlist >= 0) {
			m_audioNumber = (int)ev.param;
			const int pid = lib.bdnav_get_stream_pid(m_nav, (uint32_t)m_playlist, (uint32_t)std::max(m_playitem, 0), 0, m_audioNumber);
			if (pid > 0) {
				m_audioPid = pid;
				extra.Format(L" pid 0x%04x", pid);
				PostNotify();
			}
		}
		break;
	case BDNAV_EV_PLAYITEM: {
		m_playitem = (int)ev.param;
		char clip[16] = {};
		char desc[512] = {};
		if (m_playlist >= 0 && lib.bdnav_get_clip_info(m_nav, (uint32_t)m_playlist, ev.param, clip, sizeof(clip), desc, sizeof(desc))) {
			extra.Format(L" clip %s: %s", BDNavUTF8ToW(clip).GetString(), BDNavUTF8ToW(desc).GetString());
		}
		CheckFormatChange(extra);
		bLog = true;   // clip boundaries are rare and useful in the log
		break;
	}
	case BDNAV_EV_SEEK:
		bJump = true;
		bLog = true;   // disc-initiated seeks (BD-J resume bookmarks, chapter menus) matter for the log
		extra.Format(L" -> title time %.1f s", lib.bdnav_tell_time(m_nav) / 90000.0);
		break;
	case BDNAV_EV_POPUP:
		m_popupAvail = (int)ev.param;
		break;
	default:
		break;
	}

	if (ev.event == BDNAV_EV_PLAYLIST || ev.event == BDNAV_EV_SEEK) {
		QueueMarker();
	}
	if (ev.event == BDNAV_EV_PLAYLIST || ev.event == BDNAV_EV_PLAYITEM || ev.event == BDNAV_EV_SEEK) {
		QueueBoundary();   // the time stamps of the data that follows start somewhere else
	}
	if (ev.event == BDNAV_EV_PLAYLIST || ev.event == BDNAV_EV_SEEK || ev.event == BDNAV_EV_PLAYITEM
			|| ev.event == BDNAV_EV_TITLE || ev.event == BDNAV_EV_PLAYLIST_STOP) {
		m_bJumpEventPending = true;
	}

	if (ev.event == BDNAV_EV_END_OF_TITLE) {
		m_bNaturalEnd = true;
	}
	if (bJump && m_bNaturalEnd) {
		// the title/playlist ended and the disc continues by itself (intro -> menu): the buffered data
		// of the old playlist still has to be shown, it is not a user jump even if a key was pressed
		if (m_bUserJumpPending) {
			extra += L" [natural end, no flush]";
		}
		m_bUserJumpPending = false;
		m_dwJumpArmTick = 0;
	}
	if (bJump) {
		m_bNaturalEnd = false;
	}
	if (bJump && m_bUserJumpPending && ::GetTickCount() - m_dwUserActionTick < kUserJumpWindow) {
		m_bUserJumpPending = false;
		m_bFlushRequest = true;   // jump requested by the user: drop data buffered for the old position
		m_dwLastFlushTick = ::GetTickCount();
		m_flushTotal = m_total;
		// BD-J keeps reading the old playlist until the new title starts its first playlist: drop that too
		m_dwJumpArmTick = (ev.event == BDNAV_EV_TITLE) ? ::GetTickCount() : 0;
		extra += L" [flush]";
	} else if (ev.event == BDNAV_EV_PLAYLIST && m_dwJumpArmTick && ::GetTickCount() - m_dwJumpArmTick < 5000) {
		m_dwJumpArmTick = 0;
		m_bFlushRequest = true;
		m_dwLastFlushTick = ::GetTickCount();
		m_flushTotal = m_total;
		extra += L" [flush: first playlist after the jump]";
	}

	// UO_MASK_CHANGED is handled above (logged only on an actual bit change, like KEY_INTEREST_TABLE) --
	// do not blanket-suppress it here, or a real mask change (e.g. select/activate newly masked) is lost.
	if (ev.event == BDNAV_EV_IDLE || ev.event == BDNAV_EV_STILL_TIME) {
		bLog = false;   // repeated many times per second
	}
	const bool bRepeat = (ev.event == BDNAV_EV_END_OF_TITLE && m_lastEvent == BDNAV_EV_END_OF_TITLE);
	m_lastEvent = ev.event;
	switch (ev.event) {
	case BDNAV_EV_TITLE: case BDNAV_EV_PLAYLIST: case BDNAV_EV_MENU: case BDNAV_EV_STILL:
	case BDNAV_EV_END_OF_TITLE: case BDNAV_EV_ERROR: case BDNAV_EV_READ_ERROR: case BDNAV_EV_ENCRYPTED:
		bLog = true;
		break;
	default:
		break;
	}
	// diagnostics: a short post-click window (armed by Mouse() on a successful activate) shows every
	// event -- including the ones silenced above as "repeated many times per second" -- so a click
	// that produces no visible effect can be told apart from one that produces no effect AT ALL.
	const int postClickBudget = m_nPostClickEventBudget.load();
	const bool bPostClick = postClickBudget > 0;
	if (bPostClick) {
		m_nPostClickEventBudget.fetch_sub(1);
	}
	if ((bLog || bPostClick) && !bRepeat && (m_logBudget > 0 || bPostClick)) {
		if (!bPostClick) {
			m_logBudget--;
		}
		CString m;
		m.Format(L"%sevent %s %u%s (read %.1f MB)", bPostClick ? L"post-click: " : L"",
			EventName(ev.event), ev.param, extra.GetString(), m_total / 1048576.0);
		BDNavLog(m);
	}
}

bool CBDNavigator::ClipSig(int playlist, int item, CString& v, CString& a)
{
	// m_csNav held. desc: "V: 1011=HEVC/f8 1015=HEVC/f6 A: 1100=LPCM/f1/r1/jpn 1101=AC3/... PG:1 IG:0"
	v.Empty();
	a.Empty();
	char clip[16] = {};
	char desc[1024] = {};
	if (playlist < 0 || !CBDNavLib::Get().bdnav_get_clip_info(m_nav, (uint32_t)playlist, (uint32_t)std::max(item, 0), clip, sizeof(clip), desc, sizeof(desc))) {
		return false;
	}
	const CString d = BDNavUTF8ToW(desc);
	const int iA  = d.Find(L" A:");
	const int iPG = d.Find(L" PG:");
	if (iA < 0 || iPG < iA) {
		return false;
	}
	v = d.Mid(2, iA - 2).Trim();
	int pos = 0;
	const CString aud = d.Mid(iA + 3, iPG - iA - 3);
	for (CString t = aud.Tokenize(L" ", pos); !t.IsEmpty(); t = aud.Tokenize(L" ", pos)) {
		const int slash = t.Find(L'/');
		a += (a.IsEmpty() ? L"" : L" ") + (slash > 0 ? t.Left(slash) : t);   // "1100=LPCM"
	}
	return true;
}

static CString BDNavVideoCodecs(const CString& v)
{
	// "1011=HEVC/f8 1015=HEVC/f6" -> "1011=HEVC 1015=HEVC" (resolution / frame rate: handled by the decoder)
	CString r;
	int pos = 0;
	for (CString t = v.Tokenize(L" ", pos); !t.IsEmpty(); t = v.Tokenize(L" ", pos)) {
		const int slash = t.Find(L'/');
		r += (r.IsEmpty() ? L"" : L" ") + (slash > 0 ? t.Left(slash) : t);
	}
	return r;
}

bool CBDNavigator::CheckFormatChange(CString& extra)
{
	// m_csNav held
	CString v, a;
	if (m_bSegmentEnd || !m_bGraphSig || !ClipSig(m_playlist, m_playitem, v, a)) {
		return false;
	}
	char clip[16] = {};
	char desc[1024] = {};
	CBDNavLib::Get().bdnav_get_clip_info(m_nav, (uint32_t)m_playlist, (uint32_t)std::max(m_playitem, 0), clip, sizeof(clip), desc, sizeof(desc));
	const char* pg = strstr(desc, " PG:");
	const int nPG = pg ? atoi(pg + 4) : 0;

	bool bNewAudio = false;
	int pos = 0;
	for (CString t = a.Tokenize(L" ", pos); !t.IsEmpty(); t = a.Tokenize(L" ", pos)) {
		if ((L" " + m_graphSigA + L" ").Find(L" " + t + L" ") < 0) {
			bNewAudio = true;   // a new audio stream or another coding type on a PID
		}
	}
	if (v == m_graphSigV && !bNewAudio && !(nPG > 0 && m_graphPG == 0)) {
		return false;
	}

	// the graph stays if the video codec stays: the splitter takes the new audio / subtitle streams
	// from the clip info and switches the audio decoder in-band (P3-2)
	CString why;
	if (!m_bSoftSwitch) {
		why = L"switching in the running graph disabled (bdnav_nosoftswitch.txt)";
	} else if (BDNavVideoCodecs(v) != BDNavVideoCodecs(m_graphSigV)) {
		why = L"other video codec";
	} else if (a.IsEmpty() && !m_graphSigA.IsEmpty()) {
		// audio -> no audio: still rebuilds (no real test case for this direction yet, see HANDOVER)
		why = L"no audio in the new clip";
	} else if (m_graphSigA.IsEmpty() && !a.IsEmpty()) {
		// BDMenu: no audio -> has audio (e.g. the silent intro before the first menu clip on a disc).
		// The splitter always keeps a silent placeholder audio pin on a clip with no real audio
		// (see AddPlaceholderAudioStream()), so the graph already has an audio pin to switch
		// in-band (BDNavClipChange) and does not need to rebuild just for this.
	}
	CString clpi;
	if (why.IsEmpty()) {
		clpi = clip[0] ? WriteClipInfoFile(clip) : CString();
		if (clpi.IsEmpty()) {
			why = L"clip info not available";
		}
	}
	m_graphSigV = v;
	m_graphSigA = a;
	m_graphPG   = nPG;

	if (why.IsEmpty()) {
		Marker m = {};
		m.flags    = kMarkClipChange;
		m.clipInfo = clpi;
		m_pendingMarkers.push_back(m);
		extra += L" [format change -> switched in the running graph]";
		return true;
	}

	m_bSegmentEnd = true;
	QueueMarker();     // time anchor for the first data of the new graph
	extra += L" [format change -> rebuild graph: " + why + L"]";
	return true;
}

CString CBDNavigator::WriteClipInfoFile(const char* clip)
{
	// m_csNav held
	if (!m_nav || m_strTempDir.IsEmpty() || !clip || !clip[0]) {
		return L"";
	}
	auto& lib = CBDNavLib::Get();
	std::vector<uint8_t> data(16 * 1024 * 1024);
	const CStringA rel = CStringA("BDMV/CLIPINF/") + clip + ".clpi";
	const int n = lib.bdnav_read_file(m_nav, rel, data.data(), (int)data.size());
	if (n <= 0) {
		BDNavLog(L"clip info: cannot read " + CString(rel));
		return L"";
	}

	const CString bdmv = m_strTempDir + L"\\BDMV";
	::CreateDirectoryW(bdmv, nullptr);
	::CreateDirectoryW(bdmv + L"\\CLIPINF", nullptr);
	::CreateDirectoryW(bdmv + L"\\STREAM", nullptr);
	const CString clpi = bdmv + L"\\CLIPINF\\" + BDNavUTF8ToW(clip) + L".clpi";
	FILE* f = nullptr;
	if (_wfopen_s(&f, clpi, L"wb") != 0 || !f) {
		BDNavLog(L"clip info: cannot write " + clpi);
		return L"";
	}
	fwrite(data.data(), 1, (size_t)n, f);
	fclose(f);
	if (std::find(m_tempFiles.begin(), m_tempFiles.end(), clpi) == m_tempFiles.end()) {
		m_tempFiles.push_back(clpi);
	}
	return clpi;
}

void CBDNavigator::OnClipChangeDone(HRESULT hr)
{
	// splitter (demux) thread
	if (FAILED(hr)) {
		RequestRebuild(L"the running graph cannot switch to the new clip");
	} else {
		m_dwSoftSwitchTick = ::GetTickCount() | 1;
		if (m_hNotify) {
			::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, kNotifyStreams, 0);
		}
	}
}

bool CBDNavigator::RequestRebuild(LPCWSTR why)
{
	CAutoLock lock(&m_csNav);
	if (!m_nav || !m_bPlaying || m_bSegmentEnd) {
		return false;
	}
	m_bSegmentEnd = true;
	m_bRebuildPending = true;
	m_dwSoftSwitchTick = 0;
	QueueMarker();   // time anchor for the first data of the new graph
	BDNavLog(CString(L"stream: ") + why + L" -> new playback graph now");
	if (m_hNotify) {
		::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, kNotifyRebuild, 1);
	}
	return true;
}

void CBDNavigator::ShiftStreamTimes(REFERENCE_TIME rtDelta)
{
	{
		CAutoLock lock(&m_csAnchor);
		for (auto& a : m_anchors) {
			a.rt += rtDelta;
		}
	}
	{
		CAutoLock lock(&m_csPlane);
		if (m_rtShowAt >= 0) {
			m_rtShowAt = std::max<REFERENCE_TIME>(0, m_rtShowAt + rtDelta);
		}
	}
}

void CBDNavigator::QueueBoundary()
{
	// m_csNav held
	if (m_bSegmentEnd) {
		return;   // the next graph starts with this data anyway
	}
	Marker m = {};
	m.flags = kMarkClipChange;   // empty clipInfo: time stamps only
	m_pendingMarkers.push_back(m);
}

int CBDNavigator::GetDiscAudioPid()
{
	CAutoLock lock(&m_csNav);
	if (!m_nav || m_audioNumber < 1 || m_playlist < 0) {
		return -1;
	}
	return CBDNavLib::Get().bdnav_get_stream_pid(m_nav, (uint32_t)m_playlist, (uint32_t)std::max(m_playitem, 0), 0, m_audioNumber);
}

int CBDNavigator::GetDiscSubtitlePid(bool& bEnabled)
{
	CAutoLock lock(&m_csNav);
	bEnabled = m_pgEnabled;
	if (!m_nav || m_pgNumber < 1 || m_playlist < 0) {
		return -1;
	}
	return CBDNavLib::Get().bdnav_get_stream_pid(m_nav, (uint32_t)m_playlist, (uint32_t)std::max(m_playitem, 0), 1, m_pgNumber);
}

bool CBDNavigator::IsSegmentPlayedOut()
{
	CAutoLock lock(&m_csReader);
	return !m_pReader || m_pReader->IsPlayedOut();
}

int CBDNavigator::SegmentRemainingMs()
{
	CAutoLock lock(&m_csReader);
	return m_pReader ? m_pReader->RemainingMs() : -1;
}

void CBDNavigator::ClearReader(CBDNavReader* pReader)
{
	// the old graph's reader may be destroyed after the new one registered itself
	CAutoLock lock(&m_csReader);
	if (m_pReader == pReader) {
		m_pReader = nullptr;
	}
}

void CBDNavigator::DumpNewSegment()
{
	// m_csNav held
	if (m_dumpFile) {
		fclose(m_dumpFile);
		m_dumpFile = nullptr;
	}
	if (!::PathFileExistsW(BDNavGetDataDir() + L"\\bdnav_dump.txt") || m_dumpBytes > 4000ull * 1024 * 1024) {
		return;
	}
	const CString dir = BDNavGetDataDir() + L"\\dump";
	::CreateDirectoryW(dir, nullptr);
	CString path;
	path.Format(L"%s\\seg_%02d.m2ts", dir.GetString(), ++m_dumpSeg);
	m_dumpFile = _wfopen(path, L"wb");
	CString m;
	m.Format(L"dump: %s%s", path.GetString(), m_dumpFile ? L"" : L" (open failed)");
	BDNavLog(m);
}

void CBDNavigator::DumpData(const BYTE* p, int n)
{
	if (m_dumpFile && n > 0) {
		fwrite(p, 1, n, m_dumpFile);
		m_dumpBytes += (unsigned)n;
	}
}

void CBDNavigator::BeginSegment()
{
	{
		CAutoLock lock(&m_csNav);
		m_bSegmentEnd = false;
		m_bLeftMenuTitle = false;
		DumpNewSegment();
	}
	m_bRebuildPending = false;
	m_traceBudget = std::max(m_traceBudget, 60);     // keep tracing clip boundaries / menu timing across graphs
	m_nSlowReadBudget = std::max(m_nSlowReadBudget, 60);
	{
		// a menu that waited for this graph: its data comes first now
		CAutoLock lockP(&m_csPlane);
		m_bShowGate = false;
	}
	CAutoLock lock(&m_csAnchor);
	m_anchors.clear();
	m_bSeekPending = false;
}

void CBDNavigator::UpdateChapters()
{
	// m_csNav held
	std::vector<uint64_t> starts(1000);
	const int n = CBDNavLib::Get().bdnav_get_chapters(m_nav, (uint32_t)m_playlist, starts.data(), (int)starts.size());
	std::vector<REFERENCE_TIME> ch;
	for (int i = 0; i < n && i < (int)starts.size(); i++) {
		ch.push_back((REFERENCE_TIME)(starts[i] * 1000 / 9));
	}
	CAutoLock lock(&m_csAnchor);
	// the disc reads ahead of playback: published by GetChapters() when this playlist's data plays
	m_chapterCache[m_playlist] = std::move(ch);
	while (m_chapterCache.size() > 8) {
		auto it = m_chapterCache.begin();
		if (it->first == m_playlist || it->first == m_chaptersPlaylist) {
			++it;
		}
		if (it == m_chapterCache.end()) {
			break;
		}
		m_chapterCache.erase(it);
	}
	if (m_chaptersPlaylist < 0 && m_anchors.empty()) {
		m_chapters = m_chapterCache[m_playlist];   // nothing plays yet
		m_chaptersPlaylist = m_playlist;
		m_chaptersGen++;
	}
	PostNotify();
}

bool CBDNavigator::GetChapters(std::vector<REFERENCE_TIME>& chapters, uint32_t& gen)
{
	const REFERENCE_TIME now = GetStreamTime();
	CAutoLock lock(&m_csAnchor);
	int pl = -1;
	for (const auto& a : m_anchors) {
		if (a.rt <= now) {
			pl = a.playlist;
		}
	}
	if (pl < 0) {
		// new graph, no time anchor reached yet: its first data belongs to the playlist it was built for
		pl = !m_anchors.empty() ? m_anchors.front().playlist : m_segPlaylist.load();
	}
	if (pl >= 0 && pl != m_chaptersPlaylist) {
		auto it = m_chapterCache.find(pl);
		m_chapters = (it != m_chapterCache.end()) ? it->second : std::vector<REFERENCE_TIME>();
		m_chaptersPlaylist = pl;
		m_chaptersGen++;
	}
	if (gen == m_chaptersGen) {
		return false;
	}
	gen = m_chaptersGen;
	chapters = m_chapters;
	return true;
}

void CBDNavigator::CheckAutoMenu()
{
	// User decision 2026-11-24: if the disc goes straight into the main feature
	// (no menu shown), call up the menu automatically.
	if (m_bMenuSeen) {
		m_bAutoMenuRetry = false;   // the disc showed a menu on its own (or ours worked): nothing to do
		return;
	}
	if (m_title < 1 || m_title == 0xFFFF || m_playlistDur < kLongTitle90k) {
		return;
	}
	if (m_total - m_titleBytes < kAutoMenuBytes) {
		return;
	}

	const DWORD now = ::GetTickCount();
	if (!m_bAutoMenuDone) {
		if (now - m_titleTick < kAutoMenuDelay) {
			return;
		}

		m_bAutoMenuDone = true;
		m_dwAutoMenuTick = now;
		m_bAutoMenuRetry = true;   // armed: if no plane shows up, ask once more below
		auto& lib = CBDNavLib::Get();
		const int64_t pts = NowPts();
		if (m_popupAvail || m_bBDJTitle) {
			lib.bdnav_user_input(m_nav, pts, BDNAV_KEY_POPUP);
			BDNavLog(L"auto menu: main title started without menu -> pop-up menu");
		} else {
			const int r = lib.bdnav_menu_call(m_nav, pts);
			BDNavLog(r ? L"auto menu: main title started without menu -> top menu"
			           : L"auto menu: top menu call refused by disc");
		}
		return;
	}

	// One retry: an early request can be silently ignored while the disc is still bringing its IG
	// plane up. This keeps the early fire safe -- the worst case is the old flat 2.5 s wait.
	if (m_bAutoMenuRetry && now - m_dwAutoMenuTick >= kAutoMenuRetryDelay) {
		m_bAutoMenuRetry = false;
		auto& lib = CBDNavLib::Get();
		const int64_t pts = NowPts();
		if (m_popupAvail || m_bBDJTitle) {
			lib.bdnav_user_input(m_nav, pts, BDNAV_KEY_POPUP);
			BDNavLog(L"auto menu: no menu plane yet -> pop-up menu retried");
		} else {
			const int r = lib.bdnav_menu_call(m_nav, pts);
			BDNavLog(r ? L"auto menu: no menu plane yet -> top menu retried"
			           : L"auto menu: top menu retry refused by disc");
		}
	}
}

void CBDNavigator::CheckHoverHeartbeat()
{
	// m_csNav held. Diagnostic only: periodically re-check the IG hit-test at the cursor's last known
	// position while it sits still on an interactive HDMV title with no click -- the normal mouse-move
	// path (CBDNavigator::Mouse) only runs when Windows actually sends a new position, so a cursor that
	// truly never moves produces nothing there to log. This runs from the reader thread instead, which
	// ticks every read regardless of mouse activity, so it can show whether the disc's own highlighted
	// button under that pixel ever changes (menu animation, state machine) even though the mouse didn't.
	if (m_nHoverTraceBudget <= 0 || m_bBDJTitle || !(m_titleFlags & BDNAV_TITLE_INTERACTIVE)) {
		return;
	}
	if (m_lastMouseX < 0 || m_lastMouseY < 0) {
		return;
	}
	const DWORD now = ::GetTickCount();
	if (m_dwLastHoverLogTick && now - m_dwLastHoverLogTick < 5000) {
		return;
	}
	m_dwLastHoverLogTick = now;
	m_nHoverTraceBudget--;
	// re-querying bdnav_mouse_select with the same coordinates does not move the cursor on the disc's
	// side; it only re-evaluates the hit test, same as libbluray does on any repeated mouse event
	const int r = CBDNavLib::Get().bdnav_mouse_select(m_nav, NowPts(), m_lastMouseX, m_lastMouseY);
	CString m;
	m.Format(L"menu idle: cursor at (%d,%d) hit=%d, %u ms since last input, read %.1f MB",
		m_lastMouseX, m_lastMouseY, r, m_dwUserActionTick ? now - m_dwUserActionTick : 0, m_total / 1048576.0);
	BDNavLog(m);
}

void CBDNavigator::QueueMarker(uint32_t extraFlags)
{
	// m_csNav held
	Marker m = {};
	m.title90k = CBDNavLib::Get().bdnav_tell_time(m_nav);
	m.dur90k   = m_playlistDur;
	m.playlist = m_playlist;
	m.seq      = ++m_markerSeq;
	m.flags    = ((m_titleFlags & BDNAV_TITLE_INTERACTIVE) ? kMarkInteractive : 0)
	           | (m_bBDJTitle ? kMarkBDJ : 0)
	           | (m_title == 0 ? kMarkTopMenu : 0)
	           | extraFlags;
	m_pendingMarkers.push_back(m);
}

void CBDNavigator::SetReader(CBDNavReader* pReader)
{
	CAutoLock lock(&m_csReader);
	m_pReader = pReader;
}

REFERENCE_TIME CBDNavigator::GetStreamTime()
{
	CAutoLock lock(&m_csReader);
	return m_pReader ? m_pReader->GetStreamTimeNow() : 0;
}

REFERENCE_TIME CBDNavigator::GetDeliveredVideoTime()
{
	CAutoLock lock(&m_csReader);
	return m_pReader ? m_pReader->GetDeliveredVideoNow() : 0;
}

ULONGLONG CBDNavigator::GetUnreadBytes()
{
	CAutoLock lock(&m_csReader);
	return m_pReader ? m_pReader->GetUnreadBytesNow() : 0;
}

void CBDNavigator::AddAnchor(REFERENCE_TIME rtStream, const Marker& m)
{
	Anchor a;
	a.rt       = rtStream;
	a.title    = (REFERENCE_TIME)(m.title90k * 1000 / 9);
	a.dur      = (REFERENCE_TIME)(m.dur90k * 1000 / 9);
	a.playlist = m.playlist;
	a.seq      = m.seq;
	a.flags    = m.flags;
	if (m.flags & kMarkMenuShow) {
		CAutoLock lock(&m_csPlane);
		if (m_bShowGate) {
			m_rtShowAt = rtStream;
		}
	}
	{
		CAutoLock lock(&m_csAnchor);
		// anchors at/after this stream time belong to data that was flushed
		while (!m_anchors.empty() && m_anchors.back().rt >= a.rt) {
			m_anchors.pop_back();
		}
		if (!m_anchors.empty()) {
			// several markers for the same position (seek + SEEK event, per-track reports, timeouts):
			// a later report of the same title time would move the seek bar back -> ignore it
			// (a loop restart of the same playlist is at least one playlist length later)
			const Anchor& b = m_anchors.back();
			const REFERENCE_TIME drt = a.rt - b.rt;
			if (b.playlist == a.playlist && std::abs(b.title - a.title) < 20000
					&& drt < 60000000 && drt < b.dur - 10000000) {
				return;
			}
		}
		m_anchors.push_back(a);
		while (m_anchors.size() > 16) {
			m_anchors.pop_front();
		}
	}
	if (m_bVerbose && m_traceBudget > 0) {
		m_traceBudget--;
		CString msg;
		msg.Format(L"time anchor: stream %.3f s = %05d.mpls %.3f / %.1f s", rtStream / 1e7, m.playlist, a.title / 1e7, a.dur / 1e7);
		BDNavLog(msg);
	}
}

bool CBDNavigator::GetTitlePos(REFERENCE_TIME& pos, REFERENCE_TIME& dur)
{
	pos = dur = 0;
	bool menu;
	{
		CAutoLock lock(&m_csPlane);
		// a menu that just closed counts for 3 s: e.g. Universal intro -> "resume" closes the dialog and the
		// disc starts the movie a moment later (no seek bar flash for the 24 s intro clip)
		menu = m_planeVisible || (m_dwPlaneHideTick && ::GetTickCount() - m_dwPlaneHideTick < 3000);
	}
	if (m_bRebuildPending) {
		menu = true;   // the graph is about to be replaced: keep the seek bar state of a menu clip
	}
	const REFERENCE_TIME now = GetStreamTime();
	CAutoLock lock(&m_csAnchor);
	{
		// title kind of the data that is playing now (the navigation reads ahead)
		const Anchor* cur = nullptr;
		for (const auto& a : m_anchors) {
			if (a.rt <= now) {
				cur = &a;
			}
		}
		if (cur && !m_bSeekPending) {
			const DWORD tick = ::GetTickCount();
			if (cur->flags & (kMarkTopMenu | kMarkInteractive)) {
				m_dwBarSince = 0;
				return true;   // top menu / interactive title: no seek bar
			}
			// TEMPORARY DIAGNOSTIC (2026-12-06, user-approved, no mockup needed): the "< 1 min" rule was
			// disabled so a short intro showed its own seek bar. Reason: mpv shows the intro progress
			// bar and the clip-boundary stall sits right at its end; we normally hide that bar, which
			// makes the same stall look like it happens "after the menu".
			// CLOSED 2026-12-07: the diagnostic did its job (纵横四海 intro measured 331 frames /
			// 13.7 s at 24 fps; 倩女幽魂 playlist 28.6 s -> the "29 s" in D-6). While enabled it also
			// exposed its own artifact: the bar sweeps twice on the black transition because the
			// position is reset at each of the three duration changes (intro 15.6 s -> 00005 1.0 s ->
			// menu 403.2 s). That is a display artifact of the diagnostic, not a playback defect --
			// frames advance +3/+4 per 140 ms straight across the boundary. Rule restored below.
			static const bool kTempShowShortTitleSeekBar = false;
			if (!kTempShowShortTitleSeekBar && cur->dur > 0 && cur->dur < 60 * UNITS) {
				m_dwBarSince = 0;
				return true;   // logos, warnings, short intros (< 1 min): no seek bar
			}
			// BDMenu (2026-12-05): these used to be two separate duration bands (< 10 min "short BD-J
			// menu e.g. language selection" and > 4 h "BD-J menu background loop e.g. Poor Things"),
			// leaving an unguarded gap in between. Real discs land in that gap: Lolita / 12 Angry Men /
			// A Better Tomorrow (all BD-J menu authored as a plain numbered Title, not the disc's
			// top-menu/first-play slot, so kMarkTopMenu/kMarkInteractive do not apply either) each have
			// a menu background clip around 30-60 minutes long (confirmed in bdnav.log: Lolita's menu
			// playlist reports 3480.5 s), so neither existing band caught it and the progress bar showed
			// over what is visually just a looping menu background. The two bands never needed the
			// duration split in the first place: once we already know (a) this title is BD-J and (b) our
			// own overlay plane is actually visible right now, that combination alone is the real signal
			// "this is a BD-J menu screen", independent of how long its background clip happens to run --
			// unify into one rule. (HDMV discs, e.g. KARA's own pop-up over the 2.7 h concert feature, are
			// untouched: they carry no kMarkBDJ flag at all, so this rule was never involved there.)
			// BDMenu D-11 (2026-12-08): "overlay visible" is not only a menu screen. Poor Things' feature
			// (00800.mpls, 8500 s, BD-J title 1) draws its own timeline OSD for ~5 s after every jump, so
			// the rule above hid our bar and chapter marks on each click and they came back ~3 s after
			// the OSD went away. Before 2026-12-05 the 8500 s feature fell between the two duration
			// bands and was never hidden -- this is the regression. A menu screen shows its overlay
			// from the start; a feature had its bar on screen first. So: keep the bar over the overlay
			// once this playlist's bar was established (30 s uninterrupted, or a seek-bar jump).
			if ((cur->flags & kMarkBDJ) && menu) {
				if (!(cur->playlist == m_barPlaylist && m_bBarEstablished)) {
					m_dwBarSince = 0;
					m_bBarOverOsd = false;
					return true;   // BD-J menu with its overlay visible: no seek bar, any background clip length
				}
				if (!m_bBarOverOsd) {
					m_bBarOverOsd = true;
					CString msg;
					msg.Format(L"seek bar: kept over the disc's own overlay (%05d.mpls, bar established before it appeared)", cur->playlist);
					BDNavLog(msg);
				}
			} else {
				m_bBarOverOsd = false;
				if (cur->playlist != m_barPlaylist) {
					m_barPlaylist = cur->playlist;
					m_bBarEstablished = false;
					m_dwBarSince = 0;
				}
				if (!m_dwBarSince) {
					m_dwBarSince = tick | 1;
				}
				if (!m_bBarEstablished && tick - m_dwBarSince >= 30000) {
					m_bBarEstablished = true;
					CString msg;
					msg.Format(L"seek bar: %05d.mpls established (on screen 30 s)", cur->playlist);
					BDNavLog(msg);
				}
			}
		}
	}

	if (m_bSeekPending) {
		bool done = ::GetTickCount() - m_seekTick > 8000;
		for (const auto& a : m_anchors) {
			if (a.seq >= m_seekSeq && a.rt <= now) {
				done = true;   // the seek target is playing now
			}
		}
		if (!done) {
			pos = m_seekPos;
			dur = m_anchors.empty() ? 0 : m_anchors.back().dur;
			if (dur > 0 && pos > dur) {
				pos = dur;
			}
			return dur > 0;
		}
		m_bSeekPending = false;
	}

	const Anchor* best = nullptr;
	for (const auto& a : m_anchors) {
		if (a.rt <= now) {
			best = &a;
		}
	}
	if (!best) {
		return false;
	}
	dur = best->dur;
	pos = best->title + std::max<REFERENCE_TIME>(now - best->rt, 0);
	if (dur > 0 && pos > dur) {
		pos = dur;
	}
	return true;
}

bool CBDNavigator::SeekTitle(REFERENCE_TIME pos)
{
	CUILock lock(*this);
	if (!m_nav || !m_bPlaying) {
		return false;
	}
	if (pos < 0) {
		pos = 0;
	}
	UserAction();
	m_bUserJumpPending = false;   // the flush is requested right here
	const uint64_t tick = (uint64_t)pos * 9 / 1000;
	const int64_t r = CBDNavLib::Get().bdnav_seek_time(m_nav, tick);
	CString msg;
	msg.Format(L"user: seek to %.3f s -> %lld", pos / 1e7, r);
	BDNavLog(msg);
	if (r < 0) {
		FlushLibLog();
		return false;
	}
	m_bFlushRequest = true;
	m_dwSeekWake = ::GetTickCount() | 1;
	QueueMarker();
	{
		CAutoLock lockA(&m_csAnchor);
		m_bSeekPending = true;
		m_seekSeq  = m_markerSeq;
		m_seekPos  = pos;
		m_seekTick = ::GetTickCount();
		// BDMenu D-11: a jump with the seek bar on screen proves this playlist is seekable content,
		// not a menu screen -- its bar must survive the disc's OSD that the jump triggers
		if (m_dwBarSince && m_barPlaylist >= 0) {
			m_bBarEstablished = true;
		}
	}
	FlushLibLog();
	return true;
}

void CBDNavigator::OnNotifyStatic(void* ctx, int plane, int reason)
{
	static_cast<CBDNavigator*>(ctx)->OnNotify(plane, reason);
}

// called from inside bdnav_* calls (m_csNav is held by the calling thread)
void CBDNavigator::OnNotify(int plane, int reason)
{
	if (plane != BDNAV_PLANE_IG || !m_nav) {
		return;
	}

	auto& lib = CBDNavLib::Get();
	BDNAV_PLANE p = {};
	bool visible = false;
	if (lib.bdnav_lock_plane(m_nav, BDNAV_PLANE_IG, &p)) {
		{
			CAutoLock lock(&m_csPlane);
			if (p.w > 0 && p.h > 0) {
				m_planeW = p.w;
				m_planeH = p.h;
			}
			if (reason == BDNAV_OV_FLUSH && p.argb && p.visible && p.w > 0 && p.h > 0) {
				const size_t npx = (size_t)p.w * p.h;
				// partial update (only the area the disc changed) if our copy is in sync with the dll plane
				const bool partial = m_bPlaneSynced && m_plane.size() == npx && m_planeConv.size() == npx;
				RECT dr = { 0, 0, p.w, p.h };
				if (partial) {
					dr = (p.dx1 >= p.dx0) ? RECT{ p.dx0, p.dy0, p.dx1 + 1, p.dy1 + 1 } : RECT{ 0, 0, 0, 0 };
				}
				m_plane.resize(npx);
				m_planeConv.resize(npx);
				if (dr.right > dr.left) {
					const size_t bytes = (size_t)(dr.right - dr.left) * 4;
					for (LONG y = dr.top; y < dr.bottom; y++) {
						memcpy(&m_plane[(size_t)y * p.w + dr.left], p.argb + (size_t)y * p.stride + dr.left, bytes);
					}
				}
				const RECT oldBox = m_planeBox;
				const RECT newBox = { p.x0, p.y0, p.x1 + 1, p.y1 + 1 };
				// m_planeConv is valid inside m_planeBox: convert the changed area, or the whole box if it grew
				const bool inside = partial && newBox.left >= oldBox.left && newBox.top >= oldBox.top
					&& newBox.right <= oldBox.right && newBox.bottom <= oldBox.bottom;
				RECT cv = newBox;
				if (inside) {
					cv.left = std::max(dr.left, newBox.left);
					cv.top = std::max(dr.top, newBox.top);
					cv.right = std::min(dr.right, newBox.right);
					cv.bottom = std::min(dr.bottom, newBox.bottom);
				}
				m_planeBox = newBox;
				if (!m_planeVisible && !m_bOverlayOn && m_bPlaying) {
					// BD-J menu appears: if the disc moved there by itself (no input), it is ahead of the
					// video by the read-ahead -> hold it back until that data plays. Any menu that belongs to
					// the next graph (the current one still plays out the old clip) waits for that graph.
					const DWORD now = ::GetTickCount();
					const DWORD lastInput = std::max(m_dwInputTick, m_dwUserActionTick);
					// (BD-J Xlets often draw the next menu 2-3 s after the key that started it: still "after input")
					// GetStreamTime() > 0 used to stand in for "the disc has actually started presenting
					// something"; it reads 0 for the whole intro clip right after Run(), the one case this
					// guard exists for, so it let the very first menu button through immediately. Use the
					// real one-shot paint signal from CChildView::OnPaint (via SetRealPaintSeen) instead.
					// That paint-seen signal only exists for the BD-J ARGB overlay path. Plain HDMV discs (no
					// BD-J) have no equivalent -- this used to be masked by the fact that this exact moment
					// (silent intro -> clip with audio) always forced a full graph rebuild, and
					// m_bRebuildPending alone already held the menu back. Now that this case can run as a
					// soft, in-graph clip switch (no rebuild), m_bRebuildPending stays false and nothing was
					// holding the menu back for HDMV -- it showed up as soon as the IG layer existed, which
					// can be well before the on-screen picture has actually reached that point (the reader is
					// allowed to run far ahead of real playback; see the read-ahead throttle in
					// BDNavReader.cpp). Generalise the guard with the same signal the throttle itself uses:
					// how far what has been delivered is ahead of what has actually played.
					const REFERENCE_TIME rtNow = GetStreamTime();
					const REFERENCE_TIME aheadRT = GetDeliveredVideoTime() - rtNow;
					// Every earlier version of this guard tried to PRE-JUDGE, at the instant the menu appears,
					// whether the picture has "really" fallen behind enough to be worth waiting for -- by
					// seconds-ahead thresholds (tuned through 1.5 s, then 8 s, both wrong for some disc), then
					// by comparing "which playlist is on screen" to "which playlist the data belongs to" (a
					// comparison that is itself racy: the disc's own notification that the IG plane has new
					// content, and our own bookkeeping of which playlist we are now reading, do not update in
					// lockstep). All of that was inferring an answer the disc already gives us directly:
					// BD_OVERLAY_FLUSH / BD_ARGB_OVERLAY_FLUSH carries a pts, "on video grid" -- the exact
					// title time (same 90 kHz timebase as bdnav_tell_time()/bdnav_seek_time()) this content
					// is authored to appear at. bdnav.dll now surfaces it as p.pts90k (API v8). Convert it to
					// a target stream time via the same title<->stream mapping the anchors already maintain
					// (AddAnchor()/GetTitlePos() do the same lookup the other direction), and let the existing
					// position-exact ShowGateOpen() release it -- no seconds-ahead guess, no segment-identity
					// comparison, just "has playback actually reached the point on the disc's own timeline
					// this content belongs to". Seamless same-segment cases (KARA's own pop-up) resolve to a
					// target at or before "now" and release instantly; a menu authored for the clip after an
					// intro (A Chinese Ghost Story, Last Tango) resolves to a target still ahead, and waits
					// for real playback to reach it.
					REFERENCE_TIME rtShowTarget = -1;
					bool bGotTarget = false;
					if (p.pts90k >= 0) {
						const REFERENCE_TIME targetTitle = (REFERENCE_TIME)(p.pts90k * 1000 / 9);
						CAutoLock lockA(&m_csAnchor);
						const Anchor* best = nullptr;
						for (const auto& a : m_anchors) {
							if (a.rt <= rtNow) {
								best = &a;
							}
						}
						if (!best && !m_anchors.empty()) {
							best = &m_anchors.front();   // session just started: extrapolate from the earliest we know
						}
						if (best) {
							rtShowTarget = best->rt + (targetTitle - best->title);
							bGotTarget = true;
						}
					}
					bool bHold;
					if (bGotTarget) {
						bHold = (rtShowTarget > rtNow + 400000) || m_bRebuildPending;   // 40 ms: ShowGateOpen's own tolerance
					} else {
						// no pts / no anchor yet to map it with (should not happen on a real FLUSH event;
						// kept only as a safety net) -- fall back to the previous heuristic.
						const bool bUnprompted = !lastInput || now - lastInput > 5000;
						bHold = bUnprompted || m_bRebuildPending;
					}
					if (bHold) {
						m_rtShowAt = rtShowTarget;   // may be overwritten below for the fallback path
					}
					if (m_traceBudget > 0) {
						m_traceBudget--;
						CString m;
						m.Format(L"menu plane: appears, %s (since input %d ms, rebuild pending %d, stream time %.3f s, ahead %.3f s, disc pts %I64d -> target %.3f s, got target %d)",
							bHold ? L"held back for its data to play" : L"shown immediately",
							lastInput ? (int)(now - lastInput) : -1, (int)m_bRebuildPending, rtNow / 1e7, aheadRT / 1e7,
							p.pts90k, bGotTarget ? rtShowTarget / 1e7 : -1.0, (int)bGotTarget);
						BDNavLog(m);
					}
					if (bHold) {
						m_bShowGate = true;
						m_dwGateTick = now;
						// This is a pure last-resort safety net now, not the normal release path (that is
						// ShowGateOpen()'s pts-target check: m_rtShowAt was set above from the disc's own
						// BD_OVERLAY_FLUSH/BD_ARGB_OVERLAY_FLUSH timestamp, not a guess). A fixed, generous
						// ceiling is used instead of estimating one from "how far ahead the data is": that
						// estimate under-shot by design in a case that happened to also hit a brief
						// read-ahead-buffer stall (Last Tango), releasing the menu early onto the wrong clip.
						// Only a genuinely broken disc / mapping should ever reach this ceiling.
						m_dwGateTimeoutMs = 45000;
						if (!bGotTarget) {
							// fallback path: no exact target available, nothing for ShowGateOpen's pts check to
							// compare against -- arm the old marker-based mechanism instead (QueueMarker records
							// the read position; ShowGateOpen releases once playback reaches it).
							m_rtShowAt = -1;
							m_bShowMarkerReq = true;
						}
					}
				}
				m_planeVisible = true;
				m_bPlaneSynced = true;
				// diagnostics: every IG update while the menu is already visible (a SET_BUTTON_PAGE-style
				// page switch within the same menu, e.g. clicking "Episodes" to enter its sub-list, does
				// NOT retrigger the "menu plane: appears" log above -- that only fires on invisible->visible).
				// Logging the plane size and the exact dirty rect on every flush shows whether the disc's
				// own content actually changed after a click, and whether the plane kept the SAME w/h our
				// mouse hit-test maps screen coordinates against (a size/geometry change there would explain
				// clicks that used to land on a button silently missing everything afterwards).
				if (m_nPlaneUpdateTraceBudget > 0) {
					m_nPlaneUpdateTraceBudget--;
					CString m;
					m.Format(L"menu plane: update %dx%d, dirty (%d,%d)-(%d,%d), box (%d,%d)-(%d,%d), partial=%d",
						p.w, p.h, dr.left, dr.top, dr.right, dr.bottom, newBox.left, newBox.top, newBox.right, newBox.bottom, (int)partial);
					BDNavLog(m);
				}

				// convert once: premultiplied colour, inverted alpha (MPC subpicture format)
				for (int y = cv.top; y < cv.bottom; y++) {
					const uint32_t* s = &m_plane[(size_t)y * p.w];
					uint32_t* d = &m_planeConv[(size_t)y * p.w];
					for (int x = cv.left; x < cv.right; x++) {
						const uint32_t c = s[x];
						const uint32_t a = c >> 24;
						if (a == 0) {
							d[x] = 0xFF000000;
						} else if (a == 255) {
							d[x] = c & 0x00FFFFFF;
						} else {
							const uint32_t m = a * 257 + 1;   // x*a/255 ~= (x*m) >> 16
							const uint32_t r = (((c >> 16) & 0xFF) * m) >> 16;
							const uint32_t g = (((c >> 8) & 0xFF) * m) >> 16;
							const uint32_t b = ((c & 0xFF) * m) >> 16;
							d[x] = ((255 - a) << 24) | (r << 16) | (g << 8) | b;
						}
					}
				}
			} else {
				// empty flush / hide / close: keep the last content (the main thread hides it after a short delay)
				if (m_planeVisible) {
					m_dwPlaneHideTick = ::GetTickCount();
				}
				m_planeVisible = false;
				m_bPlaneSynced = false;
				m_bShowGate = false;
				if (reason == BDNAV_OV_CLOSE) {
					m_plane.clear();
				}
			}
			m_planeVersion++;
			visible = m_planeVisible;
			m_dwPlaneTick = ::GetTickCount();
		}
		if (m_bVerbose && m_traceBudget > 0 && m_dwInputTick && m_dwPlaneTick - m_dwInputTick < 2000) {
			m_traceBudget--;
			CString m;
			m.Format(L"trace: plane v%u reason=%d visible=%d, %u ms after input", m_planeVersion, reason, visible ? 1 : 0, m_dwPlaneTick - m_dwInputTick);
			BDNavLog(m);
		}
		lib.bdnav_unlock_plane(m_nav, BDNAV_PLANE_IG);
	}

	if (visible && !m_bMenuSeen) {
		m_bMenuSeen = true;
		BDNavLog(L"menu visible");
	}
	PostNotify();
}

void CBDNavigator::PostNotify()
{
	if (m_hNotify && !m_bNotifyPending.exchange(true)) {
		::PostMessageW(m_hNotify, WM_BDNAV_NOTIFY, 0, 0);
	}
}

int CBDNavigator::SelectDiscStream(int kind, int pid, bool enable)
{
	CUILock lock(*this);
	if (!m_nav || m_playlist < 0) {
		return -1;
	}
	auto& lib = CBDNavLib::Get();
	int number = 0;
	if (pid > 0) {
		for (int n = 1; n < 256; n++) {
			const int p = lib.bdnav_get_stream_pid(m_nav, (uint32_t)m_playlist, (uint32_t)std::max(m_playitem, 0), kind, n);
			if (p < 0) {
				break;
			}
			if (p == pid) {
				number = n;
				break;
			}
		}
	} else if (kind == 1) {
		number = m_pgNumber > 0 ? m_pgNumber : 1;   // subtitles off: keep the stream number
	}
	CString m;
	if (number <= 0) {
		m.Format(L"player -> disc: %s pid 0x%04x not in %05d.mpls item %d", kind ? L"subtitle" : L"audio", pid, m_playlist, m_playitem);
		BDNavLog(m);
		return -1;
	}
	const int r = lib.bdnav_select_stream(m_nav, kind, (uint32_t)number, enable ? 1 : 0);
	if (kind == 0 && r > 0) {
		m_audioNumber = number;
	}
	if (kind == 1 && r > 0) {
		m_pgNumber = number;
		m_pgEnabled = enable;
	}
	m.Format(L"player -> disc: %s stream %d (pid 0x%04x)%s -> %d%s", kind ? L"subtitle" : L"audio", number, pid,
		kind ? (enable ? L" on" : L" off") : L"", r, r == 0 ? L" (no change or not allowed by the disc)" : L"");
	BDNavLog(m);
	FlushLibLog();
	return r;
}

bool CBDNavigator::IsRenderPending()
{
	CAutoLock lock(&m_csPlane);
	return m_bOverlayOn && m_planeVisible && m_planeVersion != m_lastRenderedVersion;
}

bool CBDNavigator::ShowGateOpen()
{
	// m_csPlane held
	if (m_bRebuildPending) {
		return false;   // the menu belongs to the next graph (the old one plays out its data first)
	}
	if (!m_bShowGate) {
		return true;
	}
	const DWORD dwWaited = ::GetTickCount() - m_dwGateTick;
	const bool timeout = dwWaited > m_dwGateTimeoutMs;
	if (timeout || (m_rtShowAt >= 0 && GetStreamTime() + 400000 >= m_rtShowAt)) {
		m_bShowGate = false;
		if (m_bVerbose || timeout) {
			CString m;
			m.Format(L"menu shown %s (%u ms after it was drawn, timeout budget was %u ms)",
				timeout ? L"(timeout -- the picture never reached it)" : L"in sync with the video", dwWaited, m_dwGateTimeoutMs);
			BDNavLog(m);
		}
		return true;
	}
	return false;
}

bool CBDNavigator::PollShowGate()
{
	CAutoLock lock(&m_csPlane);
	if (!m_bShowGate || !m_planeVisible) {
		return false;
	}
	return ShowGateOpen();
}

bool CBDNavigator::WantsRemoteKeys()
{
	if (!m_bBDJDisc) {
		return false;
	}
	const REFERENCE_TIME now = GetStreamTime();
	CAutoLock lock(&m_csAnchor);
	const Anchor* cur = nullptr;
	for (const auto& a : m_anchors) {
		if (a.rt <= now) {
			cur = &a;
		}
	}
	if (!cur) {
		return m_bBDJTitle;
	}
	// BD-J intro / warning / menu clip: the disc's remote keys; main feature: player hotkeys (seek)
	return (cur->flags & kMarkBDJ) && cur->dur < (REFERENCE_TIME)kLongTitle90k * 1000 / 9;
}

bool CBDNavigator::IsMenuVisible()
{
	CAutoLock lock(&m_csPlane);
	return m_planeVisible && ShowGateOpen();
}

bool CBDNavigator::Mouse(int x, int y, int vw, int vh, bool bClick)
{
	if (vw <= 0 || vh <= 0) {
		return false;
	}
	int pw = 1920, ph = 1080;
	{
		CAutoLock lock(&m_csPlane);
		if (m_planeW > 0 && m_planeH > 0) {
			pw = m_planeW;
			ph = m_planeH;
		}
	}
	const int px = MulDiv(x, pw, vw);
	const int py = MulDiv(y, ph, vh);
	if (px < 0 || py < 0 || px >= pw || py >= ph) {
		// diagnostics: a CLICK rejected here is completely invisible today -- no log, just a silent
		// no-op -- which looks identical, from the log's point of view, to "nothing happened" whether
		// the disc genuinely has no button there or our screen->plane mapping has drifted after a
		// page change. Only log clicks (not every hover move) to stay cheap.
		if (bClick && m_nClickTraceBudget > 0) {
			m_nClickTraceBudget--;
			CString m;
			m.Format(L"mouse click (%d,%d) -> plane coords (%d,%d) outside plane %dx%d (rejected before hit test)",
				x, y, px, py, pw, ph);
			BDNavLog(m);
		}
		return false;
	}

	CUILock lock(*this);
	if (!m_nav) {
		return false;
	}
	auto& lib = CBDNavLib::Get();
	if (!bClick && px == m_lastMouseX && py == m_lastMouseY) {
		return false;
	}
	if (bClick && px == m_lastMouseX && py == m_lastMouseY && m_nClickTraceBudget > 0) {
		// diagnostics: a click at the SAME plane position as the last processed mouse event does
		// still fall through to bdnav_mouse_select/bdnav_user_input below (the dedupe above only
		// skips non-click moves) -- this line just marks that case so the trail isn't ambiguous
		// when reading the log, no behavior change.
		m_nClickTraceBudget--;
		BDNavLog(L"mouse click at the same plane position as the last tracked move (re-querying the disc anyway)");
	}
	m_lastMouseX = px;
	m_lastMouseY = py;

	m_dwInputTick = ::GetTickCount();
	const int r = lib.bdnav_mouse_select(m_nav, NowPts(), px, py);
	// diagnostics: a trail of hit-test TRANSITIONS as the mouse moves across the menu (not every
	// move, only when the result changes) -- shows whether the disc ever reports a button anywhere
	// in the submenu after a page change, without the 1-sample-every-5s blind spot of the separate
	// idle heartbeat. HDMV only in practice: the BD-J branch below returns early on hover, so this
	// line is reached for a move there too, but BD-J menus rarely track hover this way anyway.
	if (r != m_lastHoverHit && m_nHoverTransitionTraceBudget > 0) {
		m_nHoverTransitionTraceBudget--;
		CString m;
		m.Format(L"mouse hover (%d,%d) hit test %d -> %d%s", px, py, m_lastHoverHit, r, bClick ? L" (on a click)" : L"");
		BDNavLog(m);
		m_lastHoverHit = r;
	}
	if (m_bBDJTitle) {
		// BD-J menus are made for the remote control and rarely handle the mouse:
		// a click activates the button under the cursor if the disc reports one, otherwise it is ENTER
		if (!bClick) {
			return false;
		}
		UserAction();
		const uint32_t key = r > 0 ? BDNAV_KEY_MOUSE_ACTIVATE : BDNAV_KEY_ENTER;
		const int r2 = lib.bdnav_user_input(m_nav, NowPts(), key);
		CString m;
		m.Format(L"mouse click (%d,%d) BD-J select=%d -> %s %d", px, py, r, r > 0 ? L"activate" : L"ENTER", r2);
		BDNavLog(m);
		FlushLibLog();
		return true;
	}
	if (bClick) {
		int r2 = -100;
		// diagnostics: title position (90kHz) and chapter right before/after the activate call --
		// if the disc's button command actually did something (a chapter/title jump), the position
		// or chapter should move even when no PLAYLIST/TITLE/SEEK event reaches our event loop for it
		// (some button commands are simple GPR writes or intra-title jumps that may not surface as
		// one of the events we currently log). If both stay frozen, the activate truly did nothing.
		const uint64_t tBefore = lib.bdnav_tell_time(m_nav);
		const uint32_t chBefore = lib.bdnav_get_current_chapter(m_nav);
		if (r > 0) {
			UserAction();
			r2 = lib.bdnav_user_input(m_nav, NowPts(), BDNAV_KEY_MOUSE_ACTIVATE);
			// diagnostics: "night manager" style report -- select+activate both succeed but nothing
			// visible follows for many clicks in a row. Normal activity like UO_MASK_CHANGED/IDLE is
			// silenced in HandleEvent() as noise; open a short window where even those are logged, to
			// see whether the disc does react internally (just not on screen) or truly does nothing.
			m_nPostClickEventBudget = 20;
		}
		const uint64_t tAfter = lib.bdnav_tell_time(m_nav);
		const uint32_t chAfter = lib.bdnav_get_current_chapter(m_nav);
		CString m;
		// diagnostics: the cached plane state THIS click's px,py was computed against (pw/ph above,
		// m_planeBox/m_planeVisible here) -- a click that hits a button (select=1) but produces no
		// visible effect could be clicking the right pixel against a STALE geometry (if the plane
		// stopped sending OV_FLUSH updates after a page change, m_planeBox/m_planeVisible would be
		// frozen from before that change while the disc's real button layout had already moved on).
		RECT boxNow;
		bool visNow;
		{
			CAutoLock lockP(&m_csPlane);
			boxNow = m_planeBox;
			visNow = m_planeVisible;
		}
		m.Format(L"mouse click (%d,%d) select=%d activate=%d (plane %dx%d, visible=%d, box (%ld,%ld)-(%ld,%ld), title pos %.3f -> %.3f s, chapter %u -> %u)",
			px, py, r, r2, pw, ph, (int)visNow, boxNow.left, boxNow.top, boxNow.right, boxNow.bottom,
			tBefore / 90000.0, tAfter / 90000.0, chBefore, chAfter);
		BDNavLog(m);
		FlushLibLog();
	}
	return r > 0;
}

void CBDNavigator::Key(uint32_t key)
{
	CUILock lock(*this);
	if (m_nav) {
		if (key != BDNAV_KEY_UP && key != BDNAV_KEY_DOWN && key != BDNAV_KEY_LEFT && key != BDNAV_KEY_RIGHT) {
			UserAction();   // keys that can start something (ENTER, numbers, colour keys)
		}
		m_dwInputTick = ::GetTickCount();
		const int r = CBDNavLib::Get().bdnav_user_input(m_nav, NowPts(), key);
		CString m;
		m.Format(L"user key %u -> %d", key, r);
		BDNavLog(m);
		FlushLibLog();
	}
}

void CBDNavigator::MenuCall()
{
	CUILock lock(*this);
	if (m_nav) {
		UserAction();
		const int r = CBDNavLib::Get().bdnav_menu_call(m_nav, NowPts());
		BDNavLog(r ? L"user: top menu" : L"user: top menu refused by disc");
		FlushLibLog();
	}
}

void CBDNavigator::Popup()
{
	CUILock lock(*this);
	if (!m_nav) {
		return;
	}
	UserAction();
	auto& lib = CBDNavLib::Get();
	if (m_popupAvail || m_bBDJTitle) {   // BD-J: the Xlet decides (no POPUP event)
		const int r = lib.bdnav_user_input(m_nav, NowPts(), BDNAV_KEY_POPUP);
		CString m;
		m.Format(L"user: pop-up menu -> %d", r);
		BDNavLog(m);
	} else {
		const int r = lib.bdnav_menu_call(m_nav, NowPts());
		BDNavLog(r ? L"user: pop-up n/a -> top menu" : L"user: top menu refused by disc");
	}
	FlushLibLog();
}

bool CBDNavigator::GetPlaneSize(SIZE& sz)
{
	CAutoLock lock(&m_csPlane);
	sz.cx = m_planeW > 0 ? m_planeW : 1920;
	sz.cy = m_planeH > 0 ? m_planeH : 1080;
	return true;
}

// MPC subpicture pixels: premultiplied colour, inverted alpha (0xFF000000 = transparent)
static inline uint32_t MenuToSubpic(uint32_t c)
{
	const uint32_t a = c >> 24;
	if (a == 0) {
		return 0xFF000000;
	}
	if (a == 255) {
		return c & 0x00FFFFFF;
	}
	const uint32_t r = ((c >> 16) & 0xFF) * a / 255;
	const uint32_t g = ((c >> 8) & 0xFF) * a / 255;
	const uint32_t b = (c & 0xFF) * a / 255;
	return ((255 - a) << 24) | (r << 16) | (g << 8) | b;
}

// src over dst, both in the subpicture format
static inline uint32_t BlendSubpic(uint32_t src, uint32_t dst)
{
	const uint32_t ia = src >> 24;   // 255 - alpha of the menu pixel
	if (ia == 0xFF) {
		return dst;
	}
	if (ia == 0) {
		return src;
	}
	const uint32_t ida = dst >> 24;
	const uint32_t outA = ia * ida / 255;
	const uint32_t r = std::min<uint32_t>(((src >> 16) & 0xFF) + ((dst >> 16) & 0xFF) * ia / 255, 255);
	const uint32_t g = std::min<uint32_t>(((src >> 8) & 0xFF) + ((dst >> 8) & 0xFF) * ia / 255, 255);
	const uint32_t b = std::min<uint32_t>((src & 0xFF) + (dst & 0xFF) * ia / 255, 255);
	return (outA << 24) | (r << 16) | (g << 8) | b;
}

bool CBDNavigator::RenderMenu(SubPicDesc& spd, RECT& bbox, bool bBlend)
{
	SetRectEmpty(&bbox);

	if (!m_bOverlayOn) {
		return false;
	}

	CAutoLock lock(&m_csPlane);
	if (m_plane.empty() || !spd.bits || spd.bpp != 32 || spd.w <= 0 || spd.h <= 0 || m_planeW <= 0 || m_planeH <= 0) {
		return false;
	}

	const int sw = m_planeW, sh = m_planeH;
	if ((size_t)sw * sh != m_plane.size()) {
		return false;
	}
	const RECT sb = m_planeBox;
	// destination rectangle (nearest-neighbour scaling if sizes differ)
	RECT db;
	db.left   = MulDiv(sb.left,   spd.w, sw);
	db.top    = MulDiv(sb.top,    spd.h, sh);
	db.right  = MulDiv(sb.right,  spd.w, sw);
	db.bottom = MulDiv(sb.bottom, spd.h, sh);
	db.left   = std::max<LONG>(db.left, 0);
	db.top    = std::max<LONG>(db.top, 0);
	db.right  = std::min<LONG>(db.right, spd.w);
	db.bottom = std::min<LONG>(db.bottom, spd.h);
	if (db.right <= db.left || db.bottom <= db.top) {
		return false;
	}

	const bool same = (sw == spd.w && sh == spd.h);
	if (bBlend) {
		// a subtitle is already in the subpicture: blend instead of overwriting the whole menu box
		for (LONG y = db.top; y < db.bottom; y++) {
			const int syy = same ? y : std::min(MulDiv(y, sh, spd.h), sh - 1);
			uint32_t* dst = (uint32_t*)(spd.bits + (size_t)spd.pitch * y);
			for (LONG x = db.left; x < db.right; x++) {
				const int sxx = same ? x : std::min(MulDiv(x, sw, spd.w), sw - 1);
				const uint32_t c = (same && m_planeConv.size() == m_plane.size())
					? m_planeConv[(size_t)syy * sw + sxx] : MenuToSubpic(m_plane[(size_t)syy * sw + sxx]);
				dst[x] = BlendSubpic(c, dst[x]);
			}
		}
	} else
	if (same && m_planeConv.size() == m_plane.size()) {
		const size_t bytes = (size_t)(db.right - db.left) * 4;
		for (LONG y = db.top; y < db.bottom; y++) {
			memcpy(spd.bits + (size_t)spd.pitch * y + (size_t)db.left * 4, &m_planeConv[(size_t)y * sw + db.left], bytes);
		}
	} else
	for (LONG y = db.top; y < db.bottom; y++) {
		const int syy = same ? y : std::min(MulDiv(y, sh, spd.h), sh - 1);
		const uint32_t* src = &m_plane[(size_t)syy * sw];
		uint32_t* dst = (uint32_t*)(spd.bits + (size_t)spd.pitch * y);
		for (LONG x = db.left; x < db.right; x++) {
			const int sxx = same ? x : std::min(MulDiv(x, sw, spd.w), sw - 1);
			const uint32_t c = src[sxx];
			const uint32_t a = c >> 24;
			if (a == 0) {
				dst[x] = 0xFF000000;   // transparent (MPC subpic: inverted alpha)
			} else {
				const uint32_t r = ((c >> 16) & 0xFF) * a / 255;
				const uint32_t g = ((c >> 8) & 0xFF) * a / 255;
				const uint32_t b = (c & 0xFF) * a / 255;
				dst[x] = ((255 - a) << 24) | (r << 16) | (g << 8) | b;   // premultiplied, inverted alpha
			}
		}
	}

	bbox = db;
	if (m_planeVersion != m_lastRenderedVersion) {
		m_lastRenderedVersion = m_planeVersion;
		if (m_bVerbose && m_traceBudget > 0 && m_dwInputTick) {
			m_traceBudget--;
			CString m;
			m.Format(L"trace: rendered v%u, %u ms after plane change", m_planeVersion, ::GetTickCount() - m_dwPlaneTick);
			BDNavLog(m);
		}
	}
	return true;
}
