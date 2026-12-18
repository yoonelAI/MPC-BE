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
#include "MainFrm.h"
#include "WicUtils.h"
#include "DSUtil/FileHandle.h"
#include "PlayerChildView.h"
#include "BDNav/BDNavLib.h"
#include "BDNav/BDNavigator.h"
#include <cmath>

// CChildView

CChildView::CChildView(CMainFrame* pMainFrame)
	: m_hCursor(::LoadCursorW(nullptr, IDC_ARROW))
	, m_pMainFrame(pMainFrame)
{
	LoadLogo();
}

int CChildView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CWnd::OnCreate(lpCreateStruct) == -1) {
		return -1;
	}

	int digitizerStatus = GetSystemMetrics(SM_DIGITIZER);
	if ((digitizerStatus & (NID_READY + NID_MULTI_INPUT))) {
		DLog(L"CChildView::OnCreate() : touch is ready for input + support multiple inputs");
		if (!RegisterTouchWindow()) {
			DLog(L"CChildView::OnCreate() : RegisterTouchWindow() failed");
		}
	}

	return 0;
}

void CChildView::OnMouseLeave()
{
	POINT p;
	GetCursorPos(&p);
	ScreenToClient(&p);

	CRect r;
	GetClientRect(r);
	if (!r.PtInRect(p)) {
		m_pMainFrame->StopAutoHideCursor();
	}

	m_bTrackingMouseLeave = false;
	CWnd::OnMouseLeave();
}

BOOL CChildView::PreCreateWindow(CREATESTRUCT& cs)
{
	if (!CWnd::PreCreateWindow(cs)) {
		return FALSE;
	}

	cs.style &= ~WS_BORDER;
	cs.lpszClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS, ::LoadCursorW(nullptr, IDC_ARROW), HBRUSH(COLOR_WINDOW + 1), nullptr);

	return TRUE;
}

BOOL CChildView::OnTouchInput(CPoint pt, int nInputNumber, int nInputsCount, PTOUCHINPUT pInput)
{
	return m_pMainFrame->OnTouchInput(pt, nInputNumber, nInputsCount, pInput);
}

BOOL CChildView::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message >= WM_MOUSEFIRST && pMsg->message <= WM_MYMOUSELAST) {
		CPoint point(pMsg->lParam);
		if (pMsg->message == WM_MOUSEMOVE) {
			if (m_lastMousePoint == point) {
				return FALSE;
			}

			m_lastMousePoint = point;

			if (!m_bTrackingMouseLeave) {
				TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, this->m_hWnd };
				if (TrackMouseEvent(&tme)) {
					m_bTrackingMouseLeave = true;
				}
			}
		}

		CWnd* pParent = GetParent();
		::MapWindowPoints(pMsg->hwnd, pParent->m_hWnd, &point, 1);

		const bool fInteractiveVideo = m_pMainFrame->IsInteractiveVideo();
		if (fInteractiveVideo &&
				(pMsg->message == WM_LBUTTONDOWN || pMsg->message == WM_LBUTTONUP || pMsg->message == WM_MOUSEMOVE)) {
			if (pMsg->message == WM_MOUSEMOVE) {
				VERIFY(pParent->PostMessageW(pMsg->message, pMsg->wParam, MAKELPARAM(point.x, point.y)));
			}
		} else {
			VERIFY(pParent->PostMessageW(pMsg->message, pMsg->wParam, MAKELPARAM(point.x, point.y)));
			return TRUE;
		}
	}

	return CWnd::PreTranslateMessage(pMsg);
}

void CChildView::SetVideoRect(CRect r)
{
	m_videoRect = r;
	Invalidate();
}

void CChildView::LoadLogo()
{
	CAppSettings& s = AfxGetAppSettings();

	CAutoLock cAutoLock(&m_csLogo);

	m_pBitmapResized.Release();
	m_logoRect.SetRectEmpty();

	HRESULT hr = E_FAIL;

	if (s.bLogoExternal) {
		// load external logo
		m_pBitmap.Release();
		hr = WicLoadImage(&m_pBitmap, true, s.strLogoFileName.GetString());
	}

	if (FAILED(hr)) {
		// load logo from program folder
		std::vector<LPCWSTR> logoExts = { L"png", L"bmp", L"jpg", L"jpeg", L"gif" };
		if (WicMatchDecoderFileExtension(L".webp")) {
			logoExts.emplace_back(L"webp");
		}
		if (WicMatchDecoderFileExtension(L".jxl")) {
			logoExts.emplace_back(L"jxl");
		}
		if (WicMatchDecoderFileExtension(L".heic")) {
			logoExts.emplace_back(L"heic");
		}

		const CStringW path = GetProgramDir();

		WIN32_FIND_DATAW wfd;
		HANDLE hFile = FindFirstFileW(path + L"logo.*", &wfd);
		if (hFile != INVALID_HANDLE_VALUE) {
			do {
				if ((wfd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
					const CStringW filename = wfd.cFileName;
					const CStringW ext = filename.Mid(filename.ReverseFind('.') + 1).MakeLower();

					if (std::find(logoExts.cbegin(), logoExts.cend(), ext) != logoExts.cend()) {
						m_pBitmap.Release();
						hr = WicLoadImage(&m_pBitmap, true, (path+filename).GetString());
					}
				}
			} while (FAILED(hr) && FindNextFileW(hFile, &wfd));
			FindClose(hFile);
		}
	}

	if (FAILED(hr)) {
		// load internal logo
		BYTE* data;
		UINT size;
		hr = LoadResourceFile(s.nLogoId, &data, size);
		if (FAILED(hr)) {
			s.nLogoId = DEF_LOGO;
			hr = LoadResourceFile(s.nLogoId, &data, size);
		}

		if (SUCCEEDED(hr)) {
			m_pBitmap.Release();
			hr = WicLoadImage(&m_pBitmap, true, data, size);
		}
	}

	if (m_hWnd) {
		Invalidate();
	}
}

CSize CChildView::GetLogoSize() const
{
	if (m_pBitmap) {
		UINT w, h;
		HRESULT hr = m_pBitmap->GetSize(&w, &h);
		if (SUCCEEDED(hr)) {
			return { (LONG)w, (LONG)h };
		}
	}

	return { 0, 0 };
}

void CChildView::ClearResizedImage()
{
	CAutoLock cAutoLock(&m_csLogo);

	m_pBitmapResized.Release();
}

IMPLEMENT_DYNAMIC(CChildView, CWnd)

BEGIN_MESSAGE_MAP(CChildView, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SIZE()
	ON_WM_SETCURSOR()
	ON_WM_NCHITTEST()
	ON_WM_NCLBUTTONDOWN()
	ON_WM_CREATE()
	ON_WM_MOUSELEAVE()
END_MESSAGE_MAP()

// CChildView message handlers

// BDMenu: anti-aliased spinner frame, rendered via the existing SVG rasterizer (nanosvg does the
// anti-aliasing) with the panel's background colour baked in -> a plain opaque bitmap, blitted with
// BitBlt like any other icon (no alpha blending needed). Cached per 10 deg (36 frames, built on demand).
// BDMenu loading spinner (design D4, chosen 2026-12-02): a Blu-ray player chassis at the bottom with
// a disc floating above it, spinning. The disc has three concentric, visually distinct zones like a
// real optical disc -- from the centre out: (1) the actual empty spindle hole, (2) a pale translucent
// "clear ring" of plastic around it, (3) the coloured data surface -- plus two thin rotating laser-sweep
// beams (not a full rainbow wash: a focused highlight is what reads as "laser", a flat silver disc is
// what reads as "disc" rather than an abstract colour wheel). Geometry ratios are 1:1 with the approved
// mock-up (SIZE=220 reference canvas); the blue status bar on the chassis is vertically centred on the
// same line as the two indicator lights (user-requested alignment), not at its own arbitrary midpoint.
static HBITMAP BuildBDJSpinnerFrame(int angleDeg, int size, COLORREF bk)
{
	const double s = size;   // alias matching the mock-up's "size" variable name

	// -- disc (floating, spinning part) --
	const double dcx = s * 0.5;
	const double dcy = s * 0.40;
	const double R   = s * 0.29;
	const double hubR  = R * 0.40;     // outer edge of the translucent clear ring
	const double holeR = R * 0.20;     // the real empty spindle hole, inside the clear ring
	auto discPt = [&](double a, double& x, double& y) {
		const double rad = a * 3.14159265358979 / 180.0;
		x = dcx + R * cos(rad);
		y = dcy + R * sin(rad);
	};
	const double beamWidthDeg = 14.0;   // narrow sweep, not a full-surface rainbow wash
	auto beamWedge = [&](double a0) {
		double x0, y0, x1, y1;
		discPt(a0, x0, y0);
		discPt(a0 + beamWidthDeg, x1, y1);
		CStringA p;
		p.Format("<path d=\"M%.2f,%.2f L%.2f,%.2f A%.2f,%.2f 0 0,1 %.2f,%.2f Z\" fill=\"url(#beam)\"/>",
			dcx, dcy, x0, y0, R, R, x1, y1);
		return p;
	};
	// two beams 180 deg apart (design D4; D1 used a single beam)
	const CStringA beams = beamWedge(angleDeg) + beamWedge(angleDeg + 180.0);

	// -- chassis (static part under the disc) --
	const double bodyW = s * 0.74;
	const double bodyH = s * 0.20;
	const double bodyX = (s - bodyW) / 2.0;
	const double bodyY = s * 0.66;
	// indicator lights define the alignment line the status bar must share
	const double lightCy = bodyY + bodyH * 0.5;
	const double lightR  = bodyH * 0.12;
	const double barH = bodyH * 0.2;
	const double barY = lightCy - barH / 2.0;   // vertically centred on the lights, not on its own box

	CStringA svg;
	svg.Format(
		"<svg width=\"%d\" height=\"%d\" xmlns=\"http://www.w3.org/2000/svg\">"
		"<rect x=\"0\" y=\"0\" width=\"%d\" height=\"%d\" fill=\"rgb(%d,%d,%d)\"/>"
		"<defs>"
		"<linearGradient id=\"beam\" x1=\"0%%\" y1=\"0%%\" x2=\"100%%\" y2=\"0%%\">"
		"<stop offset=\"0%%\" stop-color=\"rgb(255,150,170)\" stop-opacity=\"0.9\"/>"
		"<stop offset=\"33%%\" stop-color=\"rgb(255,220,140)\" stop-opacity=\"0.85\"/>"
		"<stop offset=\"66%%\" stop-color=\"rgb(140,225,205)\" stop-opacity=\"0.85\"/>"
		"<stop offset=\"100%%\" stop-color=\"rgb(150,190,255)\" stop-opacity=\"0.9\"/>"
		"</linearGradient>"
		"<radialGradient id=\"discfill\" cx=\"38%%\" cy=\"34%%\" r=\"80%%\">"
		"<stop offset=\"0%%\" stop-color=\"rgb(222,227,235)\"/>"
		"<stop offset=\"78%%\" stop-color=\"rgb(165,172,185)\"/>"
		"<stop offset=\"100%%\" stop-color=\"rgb(110,117,130)\"/>"
		"</radialGradient>"
		"<radialGradient id=\"clearring\" cx=\"50%%\" cy=\"50%%\" r=\"50%%\">"
		"<stop offset=\"0%%\" stop-color=\"rgb(235,238,244)\" stop-opacity=\"0.22\"/>"
		"<stop offset=\"100%%\" stop-color=\"rgb(235,238,244)\" stop-opacity=\"0.40\"/>"
		"</radialGradient>"
		"</defs>"
		// chassis body
		"<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\" rx=\"%.2f\" fill=\"rgb(45,58,82)\"/>"
		"<rect x=\"%.2f\" y=\"%.2f\" width=\"%.2f\" height=\"%.2f\" rx=\"%.2f\" fill=\"rgb(80,150,205)\"/>"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"rgb(225,110,95)\"/>"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"rgb(225,195,95)\"/>"
		// disc: (1) coloured surface, (2) laser beams, (3) ring edge stroke, (4) punch the hub back to
		// background, (5) translucent clear ring on top of that, (6) the real empty hole on top of all
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"url(#discfill)\"/>"
		"%s"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"none\" stroke=\"rgb(20,22,30)\" stroke-width=\"%.2f\"/>"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"rgb(%d,%d,%d)\"/>"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"url(#clearring)\" stroke=\"rgba(255,255,255,0.45)\" stroke-width=\"%.2f\"/>"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"rgba(255,255,255,0.30)\"/>"
		"<circle cx=\"%.2f\" cy=\"%.2f\" r=\"%.2f\" fill=\"rgb(%d,%d,%d)\" stroke=\"rgb(20,22,30)\" stroke-width=\"%.2f\"/>"
		"</svg>",
		size, size, size, size, (int)GetRValue(bk), (int)GetGValue(bk), (int)GetBValue(bk),
		bodyX, bodyY, bodyW, bodyH, s * 0.025,
		bodyX + bodyW * 0.08, barY, bodyW * 0.46, barH, barH * 0.06,
		bodyX + bodyW * 0.87, lightCy, lightR,
		bodyX + bodyW * 0.74, lightCy, lightR,
		dcx, dcy, R,
		beams.GetString(),
		dcx, dcy, R, s * 0.013,
		dcx, dcy, hubR, (int)GetRValue(bk), (int)GetGValue(bk), (int)GetBValue(bk),
		dcx, dcy, hubR, s * 0.006,
		dcx, dcy, holeR + s * 0.014,
		dcx, dcy, holeR, (int)GetRValue(bk), (int)GetGValue(bk), (int)GetBValue(bk), s * 0.006);

	CSvgImage img;
	if (!img.Load(svg.GetBuffer(0))) {
		return nullptr;
	}
	int w = size, h = size;
	return img.Rasterize(w, h);
}

CRect CChildView::GetBDJLoadingRect() const
{
	// generous fixed-size box around the window centre, only used to limit the per-frame repaint
	// to a small area instead of the whole window; the exact layout is computed in DrawBDJLoading
	CRect r;
	GetClientRect(&r);
	const CSize box(420, 240);
	const CPoint c = r.CenterPoint();
	return CRect(c.x - box.cx / 2, c.y - box.cy / 2, c.x + box.cx / 2, c.y + box.cy / 2);
}

void CChildView::DrawBDJLoading(CDC& dc)
{
	// spinner bitmap: fixed size regardless of window size (simple, cheap). Bumped up from the old
	// bare-ring design's 100px because this one now also draws the chassis under the disc (design D4,
	// 2026-12-02) -- needs a bit more room for that detail to stay legible, still a single cached BitBlt.
	constexpr int kDiskSize = 132;
	// the chassis (drawn by BuildBDJSpinnerFrame) only occupies the bitmap up to bodyY+bodyH = 0.86 of
	// kDiskSize; the rest of the square bitmap below that is empty background colour, kept only so the
	// disc has room to swing without being clipped. Laying the text out directly under kDiskSize counted
	// that empty margin as part of the gap, which is why the animation and the text looked too far apart.
	// Must stay numerically equal to (bodyY + bodyH) / size in BuildBDJSpinnerFrame -- it is not derived
	// from there automatically because that function only returns a finished bitmap, not its layout.
	constexpr double kBodyBottomRatio = 0.86;
	// both gaps share one constant so "animation -> title" and "title -> disc name" read as the same
	// spacing (user-requested, 2026-12-02: the two felt uneven even though 10 vs 6 looks close on paper --
	// DrawTextW's two different font sizes (13pt title / 10pt sub) carry their own internal leading above
	// the glyphs, which eats into the gap above each line by a different amount; tying both gaps to the
	// same raw constant is the straightforward fix for "make them equal" without trying to measure and
	// subtract each font's internal leading separately.
	constexpr int kTextGap = 8;
	const COLORREF kBkColor = RGB(11, 12, 18);

	CRect rc;
	GetClientRect(&rc);
	const CPoint center = rc.CenterPoint();

	CFont fontTitle, fontSub;
	// 2026-12-02: user asked to de-emphasize the generic "loading..." caption and make the actual
	// disc name the prominent line instead (it is the one piece of information specific to what is
	// happening) -- sizes/colours swapped from the original title-is-bigger layout; fontTitle/fontSub
	// still name which STRING each font draws (not which one is visually bigger), so the swap below
	// is only in the point sizes passed to CreatePointFont, not a variable rename.
	fontTitle.CreatePointFont(100, L"Microsoft YaHei UI", &dc);
	fontSub.CreatePointFont(130, L"Microsoft YaHei UI", &dc);

	CFont* pOldFont = dc.SelectObject(&fontTitle);
	const CString strTitle = L"\u84DD\u5149\u5149\u76D8\u52A0\u8F7D\u4E2D...";
	const CSize szTitle = dc.GetTextExtent(strTitle);
	dc.SelectObject(&fontSub);
	const CString strDisc = m_pMainFrame->m_strBDJLoadingDisc;
	const CSize szDisc = strDisc.IsEmpty() ? CSize(0, 0) : dc.GetTextExtent(strDisc);
	dc.SelectObject(pOldFont);

	// the whole block (spinner + title + disc info) is centred as one group, so it is never off-centre
	// regardless of the window size (small window / maximized / fullscreen all use this same math)
	// visibleDiskH (not the full square kDiskSize) is what the layout treats as "the animation's height",
	// so the empty margin below the chassis is not counted as extra space before the text.
	const int visibleDiskH = (int)(kDiskSize * kBodyBottomRatio + 0.5);
	const int totalH = visibleDiskH + kTextGap + szTitle.cy + (szDisc.cy > 0 ? kTextGap + szDisc.cy : 0);
	const int top = center.y - totalH / 2;

	static HBITMAP s_frames[36] = {};
	const int idx = (((m_pMainFrame->m_nBDJLoadingAngle % 360) + 360) % 360) / 10;
	if (!s_frames[idx]) {
		s_frames[idx] = BuildBDJSpinnerFrame(idx * 10, kDiskSize, kBkColor);
	}
	const int diskX = center.x - kDiskSize / 2;
	const int diskY = top;
	if (s_frames[idx]) {
		CDC memDC;
		memDC.CreateCompatibleDC(&dc);
		HBITMAP hOldBmp = (HBITMAP)::SelectObject(memDC.m_hDC, s_frames[idx]);
		dc.BitBlt(diskX, diskY, kDiskSize, kDiskSize, &memDC, 0, 0, SRCCOPY);
		::SelectObject(memDC.m_hDC, hOldBmp);
	} else {
		dc.FillSolidRect(diskX, diskY, kDiskSize, kDiskSize, kBkColor);
	}

	dc.SetBkMode(TRANSPARENT);
	dc.SelectObject(&fontTitle);
	// dimmer now: this line is just the generic status caption, not the information that matters
	dc.SetTextColor(RGB(150, 155, 168));
	CRect rl1(rc.left, top + visibleDiskH + kTextGap, rc.right, top + visibleDiskH + kTextGap + szTitle.cy);
	dc.DrawTextW(strTitle, rl1, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);

	if (szDisc.cy > 0) {
		dc.SelectObject(&fontSub);
		// brighter now: the disc name is the one piece of information specific to this load
		dc.SetTextColor(RGB(230, 233, 240));
		const int y2 = rl1.bottom + kTextGap;
		CRect rl2(rc.left + 40, y2, rc.right - 40, y2 + szDisc.cy);
		dc.DrawTextW(strDisc, rl2, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	}
	dc.SelectObject(pOldFont);
}

void CChildView::OnPaint()
{
	CPaintDC dc(this);

	if (m_pMainFrame->m_bBDJLoadingShow) {
		m_pMainFrame->m_bBDJFirstPaintLogged = false;   // armed again for the next time the cover shows
		CBDNavigator::Get().SetRealPaintSeen(false);    // still on the cover: no real frame painted this cycle
		DrawBDJLoading(dc);
		return;   // nothing else to paint behind the cover screen
	}

	// diagnostics: one-shot marker, logged to the same (locked, sequential) bdnav.log as the
	// navigation events, so its position relative to "menu plane: appears" lines shows whether the
	// disc's menu was already composited before or after the player started painting real video
	if (m_pMainFrame->m_bBDNavActive && !m_pMainFrame->m_bBDJFirstPaintLogged) {
		m_pMainFrame->m_bBDJFirstPaintLogged = true;
		BDNavLog(L"player: first real-video paint (cover screen gone)");
		CBDNavigator::Get().SetRealPaintSeen(true);
	}

	if (!m_pMainFrame->m_bDesktopCompositionEnabled) {
		m_pMainFrame->RepaintVideo();
	}
}

BOOL CChildView::OnEraseBkgnd(CDC* pDC)
{
	CAutoLock cAutoLock(&m_csLogo);

	CRect r;
	GetClientRect(r);

	if (m_pMainFrame->m_bBDJLoadingShow) {
		// plain cover (no logo blit): cheapest possible background for the loading animation
		pDC->FillSolidRect(r, RGB(11, 12, 18));
		return TRUE;
	}

	// BDMenu D-13c (2026-12-12, A Better Tomorrow): a format-change rebuild closes the graph and opens a
	// new one while the disc session stays open (m_bBDNavKeepSession). For that ~1 s the load state is
	// CLOSED / LOADING, so the code below drew the MPC-BE logo in the middle of the black view -- the
	// "small player window" that flashed on the HEVC intro -> H.264 menu change. The window size itself
	// never changed (bdnav.log: every zoom 1641x1047). A disc player shows black there: so do we.
	if (m_pMainFrame->m_eMediaLoadState != MLS_LOADED && CBDNavigator::Get().IsOpen()) {
		pDC->FillSolidRect(r, RGB(0, 0, 0));
		static DWORD s_dwLogTick = 0;
		const DWORD now = ::GetTickCount();
		if (now - s_dwLogTick > 2000) {
			s_dwLogTick = now;
			BDNavLog(L"view: logo suppressed while the disc session rebuilds its graph (black)");
		}
		return TRUE;
	}

	COLORREF bkcolor = 0;
	HRESULT hr = S_FALSE;
	CComPtr<IWICBitmapSource> pBitmapSource;

	if (m_pMainFrame->IsD3DFullScreenMode() ||
			((m_pMainFrame->m_eMediaLoadState != MLS_LOADED || m_pMainFrame->m_bAudioOnly) && !m_pMainFrame->m_bNextIsOpened)) {

		if (m_pMainFrame->m_pMainBitmap) {
			pBitmapSource = m_pMainFrame->m_pMainBitmap;
		}
		else if (m_pBitmap) {
			const WICRect wicrect = { 0,0,1,1 };
			hr = m_pBitmap->CopyPixels(&wicrect, 4, 4, (BYTE*)&bkcolor);
			bkcolor &= 0x00FFFFFF;
			pBitmapSource = m_pBitmap;
		}
	} else {
		pDC->ExcludeClipRect(m_videoRect);
	}

	if (pBitmapSource) {
		UINT width, height;
		hr = pBitmapSource->GetSize(&width, &height);

		if (SUCCEEDED(hr)) {
			int h = std::min((int)height, r.Height());
			int w = std::min(r.Width(), MulDiv(h, width, height));
			h = MulDiv(w, height, width);
			int x = std::lround(((double)r.Width() - w) / 2.0);
			int y = std::lround(((double)r.Height() - h) / 2.0);
			m_logoRect = CRect(CPoint(x, y), CSize(w, h));

			if (!m_logoRect.IsRectEmpty()) {
				if (m_pBitmapResized) {
					UINT rwidth, rheight;
					hr = m_pBitmapResized->GetSize(&rwidth, &rheight);
					if (FAILED(hr) || w != (int)rwidth || h != (int)rheight) {
						m_pBitmapResized.Release();
					}
				}

				if (!m_pBitmapResized) {
					hr = WicCreateBitmapScaled(&m_pBitmapResized, w, h, pBitmapSource);
				}

				if (SUCCEEDED(hr)) {
					HBITMAP hBitmap = nullptr;
					BYTE* data = nullptr;
					BITMAPINFO bminfo;
					hr = WicCreateDibSecton(hBitmap, &data, bminfo, m_pBitmapResized);
					::SetDIBitsToDevice(*pDC, x, y, w, h, 0, 0, 0, h, data, &bminfo, DIB_RGB_COLORS);
					pDC->ExcludeClipRect(m_logoRect);
					DeleteObject(hBitmap);
				} else {
					m_logoRect.SetRectEmpty();
				}
			}
		}
	}

	pDC->FillSolidRect(r, bkcolor);

	return TRUE;
}

void CChildView::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);

	m_pMainFrame->MoveVideoWindow();
	m_pMainFrame->UpdateThumbnailClip();
}

BOOL CChildView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (m_pMainFrame->m_bHideCursor) {
		::SetCursor(nullptr);
		return TRUE;
	}

	if (m_pMainFrame->IsSomethingLoaded() && (nHitTest == HTCLIENT)) {
		if (m_pMainFrame->m_bIsMPCVRExclusiveMode || m_pMainFrame->GetPlaybackMode() == PM_DVD) {
			return FALSE;
		}

		::SetCursor(m_hCursor);

		return TRUE;
	}

	return CWnd::OnSetCursor(pWnd, nHitTest, message);
}

LRESULT CChildView::OnNcHitTest(CPoint point)
{
	UINT nHitTest = CWnd::OnNcHitTest(point);

	WINDOWPLACEMENT wp;
	wp.length = sizeof(wp);
	m_pMainFrame->GetWindowPlacement(&wp);

	if (!m_pMainFrame->m_bFullScreen && wp.showCmd != SW_SHOWMAXIMIZED && AfxGetAppSettings().iCaptionMenuMode == MODE_BORDERLESS) {
		CRect rcClient, rcFrame;
		GetWindowRect(&rcFrame);
		rcClient = rcFrame;

		CSize sizeBorder(GetSystemMetrics(SM_CXBORDER), GetSystemMetrics(SM_CYBORDER));

		rcClient.InflateRect(-(5 * sizeBorder.cx), -(5 * sizeBorder.cy));
		rcFrame.InflateRect(sizeBorder.cx, sizeBorder.cy);

		if (rcFrame.PtInRect(point)) {
			if (point.x > rcClient.right) {
				if (point.y < rcClient.top) {
					nHitTest = HTTOPRIGHT;
				} else if (point.y > rcClient.bottom) {
					nHitTest = HTBOTTOMRIGHT;
				} else {
					nHitTest = HTRIGHT;
				}
			} else if (point.x < rcClient.left) {
				if (point.y < rcClient.top) {
					nHitTest = HTTOPLEFT;
				} else if (point.y > rcClient.bottom) {
					nHitTest = HTBOTTOMLEFT;
				} else {
					nHitTest = HTLEFT;
				}
			} else if (point.y < rcClient.top) {
				nHitTest = HTTOP;
			} else if (point.y > rcClient.bottom) {
				nHitTest = HTBOTTOM;
			}
		}
	}

	return nHitTest;
}

void CChildView::OnNcLButtonDown(UINT nHitTest, CPoint point)
{
	if (!m_pMainFrame->m_bFullScreen && (m_pMainFrame->IsCaptionHidden() || !AssignedMouseToCmd(MOUSE_CLICK_LEFT, 0))) {
		BYTE bFlag = 0;
		switch (nHitTest) {
			case HTTOP:
				bFlag = WMSZ_TOP;
				break;
			case HTTOPLEFT:
				bFlag = WMSZ_TOPLEFT;
				break;
			case HTTOPRIGHT:
				bFlag = WMSZ_TOPRIGHT;
				break;
			case HTLEFT:
				bFlag = WMSZ_LEFT;
				break;
			case HTRIGHT:
				bFlag = WMSZ_RIGHT;
				break;
			case HTBOTTOM:
				bFlag = WMSZ_BOTTOM;
				break;
			case HTBOTTOMLEFT:
				bFlag = WMSZ_BOTTOMLEFT;
				break;
			case HTBOTTOMRIGHT:
				bFlag = WMSZ_BOTTOMRIGHT;
				break;
		}

		if (bFlag) {
			m_pMainFrame->PostMessageW(WM_SYSCOMMAND, (SC_SIZE | bFlag), (LPARAM)POINTTOPOINTS(point));
		} else {
			CWnd::OnNcLButtonDown(nHitTest, point);
		}
	}
}
