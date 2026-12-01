/*
 * BDRemotePanel.cpp - BDMenu: on-screen remote control panel for BD-J discs
 * License: GPLv3 (same as MPC-BE)
 */

#include "stdafx.h"
#include "../MainFrm.h"
#include "../SvgHelper.h"
#include "BDRemotePanel.h"

static int BDRemoteLang() // 0 English, 1 Simplified Chinese, 2 Traditional Chinese
{
	const int cur = AfxGetAppSettings().iCurrentLanguage;
	if (cur >= 0 && cur == CMPlayerCApp::GetLanguageIndex(ID_LANGUAGE_CHINESE_SIMPLIFIED)) {
		return 1;
	}
	if (cur >= 0 && cur == CMPlayerCApp::GetLanguageIndex(ID_LANGUAGE_CHINESE_TRADITIONAL)) {
		return 2;
	}
	return 0;
}

CString BDRemoteText(int id)
{
	static const wchar_t* const en[] = {
		L"OK",
		L"Pop-up Menu",
		L"Top Menu",
		L"On-screen remote: on (click to turn off)",
		L"On-screen remote: off (click to turn on)",
		L"On-screen remote (BD-J Blu-ray menus only)",
		L"Close",
	};
	static const wchar_t* const hans[] = {
		L"\u786E\u5B9A",
		L"\u5F39\u51FA\u83DC\u5355",
		L"\u4E3B\u83DC\u5355",
		L"\u9065\u63A7\u5668\u9762\u677F\uFF1A\u5DF2\u5F00\u542F\uFF08\u70B9\u51FB\u5173\u95ED\uFF09",
		L"\u9065\u63A7\u5668\u9762\u677F\uFF1A\u5DF2\u5173\u95ED\uFF08\u70B9\u51FB\u5F00\u542F\uFF09",
		L"\u9065\u63A7\u5668\u9762\u677F\uFF08\u4EC5 BD-J \u84DD\u5149\u83DC\u5355\u53EF\u7528\uFF09",
		L"\u5173\u95ED",
	};
	static const wchar_t* const hant[] = {
		L"\u78BA\u5B9A",
		L"\u5F48\u51FA\u9078\u55AE",
		L"\u4E3B\u9078\u55AE",
		L"\u9059\u63A7\u5668\u9762\u677F\uFF1A\u5DF2\u958B\u555F\uFF08\u9EDE\u64CA\u95DC\u9589\uFF09",
		L"\u9059\u63A7\u5668\u9762\u677F\uFF1A\u5DF2\u95DC\u9589\uFF08\u9EDE\u64CA\u958B\u555F\uFF09",
		L"\u9059\u63A7\u5668\u9762\u677F\uFF08\u50C5 BD-J \u85CD\u5149\u9078\u55AE\u53EF\u7528\uFF09",
		L"\u95DC\u9589",
	};
	static_assert(std::size(en) == std::size(hans) && std::size(en) == std::size(hant), "BDRemoteText");
	if (id < 0 || id >= (int)std::size(en)) {
		return L"";
	}
	switch (BDRemoteLang()) {
		case 1:  return hans[id];
		case 2:  return hant[id];
		default: return en[id];
	}
}

// CBDRemotePanel

BEGIN_MESSAGE_MAP(CBDRemotePanel, CWnd)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_MOUSEACTIVATE()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSELEAVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_CAPTURECHANGED()
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()

bool CBDRemotePanel::CreatePanel()
{
	if (GetSafeHwnd()) {
		return true;
	}
	const CString cls = AfxRegisterWndClass(0, ::LoadCursorW(nullptr, IDC_ARROW));
	if (!CreateEx(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, cls, L"BDMenu remote", WS_POPUP,
			CRect(0, 0, 0, 0), m_pMainFrame, 0)) {
		DLog(L"CBDRemotePanel::CreatePanel() : failed");
		return false;
	}
	ModifyStyleEx(WS_EX_LAYOUTRTL, WS_EX_NOINHERITLAYOUT);
	// no SetLayeredWindowAttributes here: the panel's shape and opacity are both pushed per-pixel
	// by Compose()/UpdateLayeredWindow -- mixing the two mechanisms on the same window is not supported.
	return true;
}

void CBDRemotePanel::Layout(int scale1000)
{
	m_scale1000 = scale1000;

	m_fontLabel.DeleteObject();
	LOGFONTW lf = {};
	lf.lfHeight  = -S(16);
	lf.lfWeight  = FW_SEMIBOLD;
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfQuality = CLEARTYPE_QUALITY;
	wcscpy_s(lf.lfFaceName, L"Microsoft YaHei UI");
	m_fontLabel.CreateFontIndirectW(&lf);

	const int pad = S(12), gap = S(8), group = S(22);
	// every icon button (direction keys, OK, reset, close) and now also the four colour keys are
	// an EXACT square of this size -- the design mock-up's "38x38, border-radius 9" baseline.
	// Only the Pop-up Menu / Top Menu buttons are text labels, so they alone get a variable width.
	const int sq = S(38);
	const int y = pad;
	int x = pad;
	m_btns.clear();
	m_dividers.clear();

	auto add = [&](int cmd, int w) {
		m_btns.push_back({ cmd, CRect(x, y, x + w, y + sq) });
		x += w + gap;
	};
	auto divider = [&]() {
		const int last = x - gap;
		m_dividers.push_back(last + group / 2);
		x = last + group;
	};

	CClientDC dc(this);
	CFont* pOldF = dc.SelectObject(&m_fontLabel);
	auto textW = [&](int id) { return (int)dc.GetTextExtent(BDRemoteText(id)).cx + S(28); };

	for (int c = CMD_LEFT; c <= CMD_RIGHT; c++) {
		add(c, sq);
	}
	add(CMD_OK, sq);
	divider();
	add(CMD_POPUP, std::max(sq, textW(BDREMOTE_TXT_POPUP)));
	add(CMD_MENU, std::max(sq, textW(BDREMOTE_TXT_MENU)));
	divider();
	for (int c = CMD_RED; c <= CMD_BLUE; c++) {
		add(c, sq);   // same size as every other button now (was a cramped 32px cluster before)
	}
	divider();
	add(CMD_RESET, sq);
	add(CMD_CLOSE, sq);

	dc.SelectObject(pOldF);
	m_size = CSize(x - gap + pad, sq + 2 * pad);
}

void CBDRemotePanel::Place(const CRect& rcVideo)
{
	if (!GetSafeHwnd() || m_bDragging || rcVideo.IsRectEmpty()) {
		return;
	}
	m_rcVideo = rcVideo;

	bool bResized = false;
	if (rcVideo.Size() != m_lastVideoSize || !m_scale1000) {
		m_lastVideoSize = rcVideo.Size();
		const double dpi = m_pMainFrame->ScaleY(100) / 100.0;
		const double k = std::clamp(rcVideo.Height() / 900.0, 0.65 * dpi, 1.4 * dpi);
		int scale = (int)std::lround(k * 1000);
		Layout(scale);
		const int maxW = rcVideo.Width() * 96 / 100;
		if (m_size.cx > maxW && maxW > 0) {
			scale = std::max(250, (int)((__int64)scale * maxW / m_size.cx));
			Layout(scale);
		}
		bResized = true;
	}

	const auto& s = AfxGetAppSettings();
	int x = rcVideo.left + MulDiv(rcVideo.Width(), s.nBDRemotePosX, 1000) - m_size.cx / 2;
	int y = rcVideo.top + MulDiv(rcVideo.Height(), s.nBDRemotePosY, 1000);
	x = std::clamp(x, (int)rcVideo.left, std::max((int)rcVideo.left, (int)rcVideo.right - (int)m_size.cx));
	y = std::clamp(y, (int)rcVideo.top, std::max((int)rcVideo.top, (int)rcVideo.bottom - (int)m_size.cy));

	CRect rc;
	GetWindowRect(&rc);
	if (bResized || rc.left != x || rc.top != y || rc.Width() != m_size.cx || rc.Height() != m_size.cy) {
		SetWindowPos(nullptr, x, y, m_size.cx, m_size.cy, SWP_NOZORDER | SWP_NOACTIVATE);
	}
	if (bResized) {
		// shape now comes from Compose()'s alpha mask, not a window region -- push fresh artwork
		// at the new size right away so it is ready by the time the caller shows the window
		Compose();
	}
}

bool CBDRemotePanel::IsCursorOver() const
{
	if (!GetSafeHwnd() || !IsWindowVisible()) {
		return false;
	}
	CPoint pt;
	::GetCursorPos(&pt);
	CRect rc;
	GetWindowRect(&rc);
	return !!rc.PtInRect(pt);
}

int CBDRemotePanel::HitTest(CPoint pt) const
{
	for (const auto& b : m_btns) {
		if (b.rc.PtInRect(pt)) {
			return b.cmd;
		}
	}
	return CMD_NONE;
}

void CBDRemotePanel::Compose()
{
	if (!GetSafeHwnd() || !m_scale1000 || m_size.cx <= 0 || m_size.cy <= 0) {
		return;
	}

	// Supersample at SSx and downscale with a HALFTONE stretch: the cheapest way to anti-alias GDI's
	// RoundRect/Ellipse (neither is anti-aliased on its own) without pulling in GDI+. Icon GLYPHS
	// (arrows, checkmark, X, reset) are rendered separately through the project's existing SVG
	// pipeline (CSvgImage/nanosvg, the same one toolbar.svg and the loading spinner use) so their
	// shapes are pixel-for-pixel the same vector paths as the approved design mock-up, not a
	// hand-drawn GDI approximation of them. Compose() only runs when the panel is (re)shown,
	// resized, moved, or a button's hot/pressed state changes -- never on a timer.
	constexpr int SS = 3;
	const CSize ssSize(m_size.cx * SS, m_size.cy * SS);
	auto V  = [&](int logical) { return logical * SS; };   // a value already in S()-units -> SS canvas
	auto SV = [&](double v)    { return V(S(v)); };         // shorthand for V(S(v))
	auto SR = [&](CRect r)     { return CRect(r.left * SS, r.top * SS, r.right * SS, r.bottom * SS); };

	const COLORREF crBack = RGB(16, 18, 26);
	const CRect rcAll(0, 0, ssSize.cx, ssSize.cy);
	const int cornerR = SV(20);

	BITMAPINFO bmiSS = {};
	bmiSS.bmiHeader.biSize     = sizeof(BITMAPINFOHEADER);
	bmiSS.bmiHeader.biWidth    = ssSize.cx;
	bmiSS.bmiHeader.biHeight   = -ssSize.cy;   // top-down
	bmiSS.bmiHeader.biPlanes   = 1;
	bmiSS.bmiHeader.biBitCount = 32;

	// ---- supersampled colour canvas ----
	void* pBitsColorSS = nullptr;
	HBITMAP hbmColorSS = ::CreateDIBSection(nullptr, &bmiSS, DIB_RGB_COLORS, &pBitsColorSS, nullptr, 0);
	if (!hbmColorSS) {
		return;
	}
	CDC mdc;
	mdc.CreateCompatibleDC(nullptr);
	HBITMAP hbmOldColorSS = (HBITMAP)::SelectObject(mdc.m_hDC, hbmColorSS);
	mdc.SetBkMode(TRANSPARENT);

	// ---- supersampled alpha mask: white rounded rect (the panel's own shape) on black ----
	void* pBitsMaskSS = nullptr;
	HBITMAP hbmMaskSS = ::CreateDIBSection(nullptr, &bmiSS, DIB_RGB_COLORS, &pBitsMaskSS, nullptr, 0);
	if (!hbmMaskSS) {
		::SelectObject(mdc.m_hDC, hbmOldColorSS);
		::DeleteObject(hbmColorSS);
		return;
	}
	CDC mmask;
	mmask.CreateCompatibleDC(nullptr);
	HBITMAP hbmOldMaskSS = (HBITMAP)::SelectObject(mmask.m_hDC, hbmMaskSS);
	mmask.FillSolidRect(rcAll, RGB(0, 0, 0));
	{
		CBrush white(RGB(255, 255, 255));
		CPen* pOldP = (CPen*)mmask.SelectStockObject(NULL_PEN);
		CBrush* pOldB = mmask.SelectObject(&white);
		mmask.RoundRect(0, 0, ssSize.cx + 1, ssSize.cy + 1, cornerR, cornerR);
		mmask.SelectObject(pOldB);
		mmask.SelectObject(pOldP);
	}

	auto gradRectV = [&](CRect r, COLORREF c0, COLORREF c1) {
		TRIVERTEX tv[2] = {
			{ r.left,  r.top,    (COLOR16)(GetRValue(c0) << 8), (COLOR16)(GetGValue(c0) << 8), (COLOR16)(GetBValue(c0) << 8), 0 },
			{ r.right, r.bottom, (COLOR16)(GetRValue(c1) << 8), (COLOR16)(GetGValue(c1) << 8), (COLOR16)(GetBValue(c1) << 8), 0 },
		};
		GRADIENT_RECT gr = { 0, 1 };
		mdc.GradientFill(tv, 2, &gr, 1, GRADIENT_FILL_RECT_V);
	};
	auto fillRoundRectGrad = [&](CRect r, int radius, COLORREF c0, COLORREF c1) {
		CRgn rgn;
		rgn.CreateRoundRectRgn(r.left, r.top, r.right + 1, r.bottom + 1, radius, radius);
		mdc.SelectClipRgn(&rgn);
		gradRectV(r, c0, c1);
		mdc.SelectClipRgn(nullptr);
	};
	// soft halo behind a shape: a larger, backdrop-blended copy of the accent colour -- stands in for
	// a CSS "box-shadow: 0 0 Npx" glow (GDI has no blur); drawn once per redraw, never animated
	auto blend = [&](COLORREF a, COLORREF b, int pctA) {
		auto mix = [&](BYTE x, BYTE y) { return (BYTE)((x * pctA + y * (100 - pctA)) / 100); };
		return RGB(mix(GetRValue(a), GetRValue(b)), mix(GetGValue(a), GetGValue(b)), mix(GetBValue(a), GetBValue(b)));
	};
	// Renders an icon through the same SVG->bitmap pipeline as toolbar.svg / the BD-J spinner
	// (CSvgImage/nanosvg -- real anti-aliased vector rasterization, not a GDI line approximation),
	// then alpha-composites it straight into the colour canvas's own pixel buffer. `d` is an SVG
	// path `d=` attribute, viewBox 0 0 24 24, drawn as a round-cap/round-join stroke of colour `col`.
	// Every icon uses the SAME box size (wh), so they all occupy the same proportion of their button.
	auto drawVectorIcon = [&](const char* d, CRect rc, COLORREF col, double strokeW) {
		const CPoint c = rc.CenterPoint();
		const int wh = SV(17);   // ~44% of the 38px square -- identical ratio for every icon button
		CStringA svg;
		svg.Format("<svg viewBox=\"0 0 24 24\" width=\"24\" height=\"24\" xmlns=\"http://www.w3.org/2000/svg\">"
			"<path d=\"%s\" fill=\"none\" stroke=\"rgb(%d,%d,%d)\" stroke-width=\"%.2f\" "
			"stroke-linecap=\"round\" stroke-linejoin=\"round\"/></svg>",
			d, (int)GetRValue(col), (int)GetGValue(col), (int)GetBValue(col), strokeW);
		CSvgImage img;
		if (!img.Load(svg.GetBuffer())) {
			return;
		}
		int w = wh, h = wh;
		HBITMAP hbmIcon = img.Rasterize(w, h);
		if (!hbmIcon) {
			return;
		}
		std::vector<BYTE> buf((size_t)w * h * 4);
		BITMAPINFO bmiIcon = {};
		bmiIcon.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
		bmiIcon.bmiHeader.biWidth       = w;
		bmiIcon.bmiHeader.biHeight      = -h;   // top-down
		bmiIcon.bmiHeader.biPlanes      = 1;
		bmiIcon.bmiHeader.biBitCount    = 32;
		bmiIcon.bmiHeader.biCompression = BI_RGB;
		::GdiFlush();   // ensure mdc's GDI drawing so far is committed to memory before we touch pixels directly
		::GetDIBits(mdc.m_hDC, hbmIcon, 0, h, buf.data(), &bmiIcon, DIB_RGB_COLORS);
		::DeleteObject(hbmIcon);

		const int x0 = c.x - w / 2, y0 = c.y - h / 2;
		BYTE* base = (BYTE*)pBitsColorSS;
		for (int yy = 0; yy < h; yy++) {
			const int dy = y0 + yy;
			if (dy < 0 || dy >= ssSize.cy) {
				continue;
			}
			for (int xx = 0; xx < w; xx++) {
				const int dx = x0 + xx;
				if (dx < 0 || dx >= ssSize.cx) {
					continue;
				}
				const size_t si = ((size_t)yy * w + xx) * 4;
				const BYTE a = buf[si + 3];
				if (!a) {
					continue;
				}
				BYTE* dst = base + ((size_t)dy * ssSize.cx + dx) * 4;
				for (int ch = 0; ch < 3; ch++) {
					dst[ch] = (BYTE)(((int)buf[si + ch] * a + (int)dst[ch] * (255 - a)) / 255);
				}
			}
		}
	};

	// ---- panel background: dark glass, vertical gradient ----
	mdc.FillSolidRect(rcAll, crBack);
	gradRectV(rcAll, RGB(32, 36, 48), RGB(14, 16, 22));

	CBrush* pOldBrush = (CBrush*)mdc.SelectStockObject(NULL_BRUSH);
	{
		// accent border: stands in for the CSS gradient-glow ring around the whole bar
		CPen pen(PS_SOLID, std::max(1, SV(1.5)), RGB(110, 160, 255));
		CPen* pOldPen = mdc.SelectObject(&pen);
		mdc.RoundRect(0, 0, ssSize.cx, ssSize.cy, cornerR, cornerR);
		mdc.SelectObject(pOldPen);
	}
	{
		// dividers: short vertical glow lines (dim -> accent -> dim), matching the CSS "faded rule" look
		const COLORREF glow = RGB(120, 165, 255);
		for (const int x0 : m_dividers) {
			const int x = V(x0);
			const int yTop = SV(18), yBot = ssSize.cy - SV(18), yMid = (yTop + yBot) / 2;
			const int w = std::max(1, SV(1));
			gradRectV(CRect(x - w, yTop, x + w, yMid), crBack, glow);
			gradRectV(CRect(x - w, yMid, x + w, yBot), glow, crBack);
		}
	}

	const COLORREF keyColors[] = { RGB(230, 70, 85), RGB(60, 210, 140), RGB(255, 200, 75), RGB(90, 170, 255) };

	for (const auto& b : m_btns) {
		const bool hot    = (b.cmd == m_hot);
		const bool down   = hot && (b.cmd == m_pressed);
		const CRect rc    = SR(b.rc);
		const CPoint c    = rc.CenterPoint();
		const int radius  = SV(9);   // matches the design mock-up's "border-radius:9px" on a 38px square

		if (b.cmd >= CMD_RED && b.cmd <= CMD_BLUE) {
			// colour keys: now the SAME glass square as every other button ("方案B" squares, picked
			// by the user), sized the same as the rest of the row -- not a small cramped circle
			COLORREF bg0 = RGB(50, 56, 70), bg1 = RGB(38, 43, 56);
			if (hot) {
				bg0 = down ? RGB(60, 110, 200) : RGB(84, 140, 230);
				bg1 = down ? RGB(44, 86, 168)  : RGB(60, 108, 196);
			}
			fillRoundRectGrad(rc, radius, bg0, bg1);

			const COLORREF col = keyColors[b.cmd - CMD_RED];
			const int rr = SV(10);
			const int haloR = hot ? SV(15) : SV(12);
			CBrush haloBrush(blend(col, bg0, hot ? 55 : 30));
			CPen nullPen(PS_NULL, 0, (COLORREF)0);   // disambiguate: CPen's 3rd-arg overloads (COLORREF vs LOGBRUSH*) both accept a bare 0
			CBrush* pB = mdc.SelectObject(&haloBrush);
			CPen* pP = mdc.SelectObject(&nullPen);
			mdc.Ellipse(c.x - haloR, c.y - haloR, c.x + haloR, c.y + haloR);
			CBrush dotBrush(down ? blend(col, RGB(0, 0, 0), 80) : col);
			CPen ring(PS_SOLID, std::max(1, SV(2)), RGB(255, 255, 255));
			mdc.SelectObject(&dotBrush);
			if (hot) {
				mdc.SelectObject(&ring);
			}
			mdc.Ellipse(c.x - rr, c.y - rr, c.x + rr, c.y + rr);
			mdc.SelectObject(pB);
			mdc.SelectObject(pP);
			continue;
		}

		if (b.cmd == CMD_OK) {
			// primary action: a blue-violet diagonal gradient pill, with a glow halo on hover
			if (hot) {
				CRect halo(rc); halo.InflateRect(SV(5), SV(5));
				CRgn rgn;
				rgn.CreateRoundRectRgn(halo.left, halo.top, halo.right + 1, halo.bottom + 1, radius + SV(5), radius + SV(5));
				CBrush haloBrush(blend(RGB(130, 170, 255), crBack, 45));
				CPen nullPen(PS_NULL, 0, (COLORREF)0);
				CBrush* pB = mdc.SelectObject(&haloBrush);
				CPen* pP = mdc.SelectObject(&nullPen);
				mdc.SelectClipRgn(&rgn);
				mdc.RoundRect(halo, CPoint(radius + SV(5), radius + SV(5)));
				mdc.SelectClipRgn(nullptr);
				mdc.SelectObject(pB);
				mdc.SelectObject(pP);
			}
			const COLORREF c0 = down ? RGB(55, 120, 210) : RGB(77, 163, 255);
			const COLORREF c1 = down ? RGB(120, 80, 210) : RGB(154, 107, 255);
			fillRoundRectGrad(rc, radius, c0, c1);
			drawVectorIcon("M5 13l4 4L19 7", rc, RGB(255, 255, 255), 2.6);   // same path as the approved mock-up
			continue;
		}

		// everything else: idle = the SAME subtle glass square for all of them (reset, close, popup,
		// menu, arrows all look alike at rest); hot = brighter glass, with close turning red (the
		// familiar "danger" cue) instead of the generic blue
		COLORREF bg0 = RGB(50, 56, 70), bg1 = RGB(38, 43, 56), fg = RGB(226, 230, 242);
		if (b.cmd == CMD_CLOSE && hot) {
			bg0 = down ? RGB(150, 55, 60) : RGB(200, 70, 78);
			bg1 = down ? RGB(110, 35, 42) : RGB(160, 50, 60);
			fg = RGB(255, 255, 255);
		} else if (hot) {
			bg0 = down ? RGB(60, 110, 200) : RGB(84, 140, 230);
			bg1 = down ? RGB(44, 86, 168)  : RGB(60, 108, 196);
			fg = RGB(255, 255, 255);
		}
		fillRoundRectGrad(rc, radius, bg0, bg1);

		if (b.cmd >= CMD_LEFT && b.cmd <= CMD_RIGHT) {
			// exact paths from the approved mock-up (chevron, not a solid triangle)
			const char* d = (b.cmd == CMD_UP)   ? "M18 15l-6-6-6 6"
			              : (b.cmd == CMD_DOWN) ? "M6 9l6 6 6-6"
			              : (b.cmd == CMD_LEFT) ? "M15 18l-6-6 6-6"
			              :                       "M9 18l6-6-6-6";
			drawVectorIcon(d, rc, fg, 2.2);
		} else if (b.cmd == CMD_POPUP || b.cmd == CMD_MENU) {
			// text label (user's choice: Chinese), not an icon -- the button's width already
			// grew in Layout() to fit this text, so it is the one button shape allowed to not be square
			// BUG FIXED HERE: mdc is the 3x-supersampled canvas (every size used on it goes through
			// SV()/V()/SR()), but m_fontLabel was built at the PLAIN scale in Layout() for measuring
			// text width there. Selecting that plain-scale font directly into mdc drew the text at
			// 1/3 its intended size relative to the button square -- "ant-sized" text. Build a
			// second font here, sized for this supersampled canvas (SV, not S), and use that instead.
			const CString text = (b.cmd == CMD_POPUP) ? BDRemoteText(BDREMOTE_TXT_POPUP) : BDRemoteText(BDREMOTE_TXT_MENU);
			CFont fontSS;
			LOGFONTW lf = {};
			lf.lfHeight  = -SV(16);
			lf.lfWeight  = FW_SEMIBOLD;
			lf.lfCharSet = DEFAULT_CHARSET;
			lf.lfQuality = CLEARTYPE_QUALITY;
			wcscpy_s(lf.lfFaceName, L"Microsoft YaHei UI");
			fontSS.CreateFontIndirectW(&lf);
			CFont* pF = mdc.SelectObject(&fontSS);
			mdc.SetTextColor(fg);
			CRect r = rc;
			mdc.DrawTextW(text, r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
			mdc.SelectObject(pF);
		} else if (b.cmd == CMD_RESET) {
			// exact path from the approved mock-up: lucide-style counter-clockwise "undo" arrow
			drawVectorIcon("M3 12a9 9 0 1 0 2.6-6.4M3 4v5h5", rc, fg, 2.1);
		} else if (b.cmd == CMD_CLOSE) {
			// exact path from the approved mock-up
			drawVectorIcon("M6 6l12 12M18 6L6 18", rc, fg, 2.3);
		}
	}

	mdc.SelectObject(pOldBrush);

	// ---- downscale both the colour canvas and the alpha mask to the real (screen) size ----
	BITMAPINFO bmiFinal = bmiSS;
	bmiFinal.bmiHeader.biWidth  = m_size.cx;
	bmiFinal.bmiHeader.biHeight = -m_size.cy;

	void* pBitsColor = nullptr;
	HBITMAP hbmColor = ::CreateDIBSection(nullptr, &bmiFinal, DIB_RGB_COLORS, &pBitsColor, nullptr, 0);
	void* pBitsMask = nullptr;
	HBITMAP hbmMask = ::CreateDIBSection(nullptr, &bmiFinal, DIB_RGB_COLORS, &pBitsMask, nullptr, 0);
	if (!hbmColor || !hbmMask) {
		if (hbmColor) {
			::DeleteObject(hbmColor);
		}
		if (hbmMask) {
			::DeleteObject(hbmMask);
		}
		::SelectObject(mdc.m_hDC, hbmOldColorSS);
		::DeleteObject(hbmColorSS);
		::SelectObject(mmask.m_hDC, hbmOldMaskSS);
		::DeleteObject(hbmMaskSS);
		return;
	}

	CDC fdcColor, fdcMask;
	fdcColor.CreateCompatibleDC(nullptr);
	HBITMAP hbmOldColor = (HBITMAP)::SelectObject(fdcColor.m_hDC, hbmColor);
	fdcMask.CreateCompatibleDC(nullptr);
	HBITMAP hbmOldMask = (HBITMAP)::SelectObject(fdcMask.m_hDC, hbmMask);

	// HALFTONE gives GDI's best available box-filtered resample, which is what turns the 3x-oversized
	// hard edges (both the artwork and the rounded-corner mask) into anti-aliased ones at final size.
	// GdiFlush() first: our direct pixel writes into pBitsColorSS (drawVectorIcon) must be committed
	// before StretchBlt reads that same memory through a GDI call.
	::GdiFlush();
	fdcColor.SetStretchBltMode(HALFTONE);
	fdcColor.SetBrushOrg(0, 0);
	fdcColor.StretchBlt(0, 0, m_size.cx, m_size.cy, &mdc, 0, 0, ssSize.cx, ssSize.cy, SRCCOPY);
	fdcMask.SetStretchBltMode(HALFTONE);
	fdcMask.SetBrushOrg(0, 0);
	fdcMask.StretchBlt(0, 0, m_size.cx, m_size.cy, &mmask, 0, 0, ssSize.cx, ssSize.cy, SRCCOPY);

	// combine into premultiplied BGRA: alpha = the mask's coverage (0..255) scaled by the panel's
	// overall opacity (230/255, the same constant the old SetLayeredWindowAttributes(LWA_ALPHA) used)
	const BYTE* maskBytes = (const BYTE*)pBitsMask;
	BYTE* colorBytes = (BYTE*)pBitsColor;
	const size_t n = (size_t)m_size.cx * (size_t)m_size.cy;
	for (size_t i = 0; i < n; i++) {
		const BYTE coverage = maskBytes[i * 4 + 1];   // green channel of the white-on-black mask
		const BYTE a = (BYTE)((int)coverage * 230 / 255);
		BYTE& bl = colorBytes[i * 4 + 0];
		BYTE& gr = colorBytes[i * 4 + 1];
		BYTE& rd = colorBytes[i * 4 + 2];
		BYTE& al = colorBytes[i * 4 + 3];
		bl = (BYTE)((int)bl * a / 255);
		gr = (BYTE)((int)gr * a / 255);
		rd = (BYTE)((int)rd * a / 255);
		al = a;
	}

	BLENDFUNCTION bf = {};
	bf.BlendOp = AC_SRC_OVER;
	bf.SourceConstantAlpha = 255;   // per-pixel alpha already baked into the bitmap above
	bf.AlphaFormat = AC_SRC_ALPHA;
	CPoint ptSrc(0, 0);
	HDC hdcScreen = ::GetDC(nullptr);
	::UpdateLayeredWindow(m_hWnd, hdcScreen, nullptr, &m_size, fdcColor.m_hDC, &ptSrc, 0, &bf, ULW_ALPHA);
	::ReleaseDC(nullptr, hdcScreen);

	::SelectObject(fdcColor.m_hDC, hbmOldColor);
	::DeleteObject(hbmColor);
	::SelectObject(fdcMask.m_hDC, hbmOldMask);
	::DeleteObject(hbmMask);
	::SelectObject(mdc.m_hDC, hbmOldColorSS);
	::DeleteObject(hbmColorSS);
	::SelectObject(mmask.m_hDC, hbmOldMaskSS);
	::DeleteObject(hbmMaskSS);
}

void CBDRemotePanel::Redraw()
{
	if (GetSafeHwnd()) {
		Compose();
	}
}

void CBDRemotePanel::SavePos()
{
	if (m_rcVideo.Width() <= 0 || m_rcVideo.Height() <= 0) {
		return;
	}
	CRect rc;
	GetWindowRect(&rc);
	auto& s = AfxGetAppSettings();
	s.nBDRemotePosX = std::clamp(MulDiv(rc.CenterPoint().x - m_rcVideo.left, 1000, m_rcVideo.Width()), 0, 1000);
	s.nBDRemotePosY = std::clamp(MulDiv(rc.top - m_rcVideo.top, 1000, m_rcVideo.Height()), 0, 1000);
}

void CBDRemotePanel::ResetPos()
{
	auto& s = AfxGetAppSettings();
	s.nBDRemotePosX = 500;
	s.nBDRemotePosY = 30;
	if (!m_rcVideo.IsRectEmpty()) {
		const int x = m_rcVideo.left + MulDiv(m_rcVideo.Width(), s.nBDRemotePosX, 1000) - m_size.cx / 2;
		const int y = m_rcVideo.top + MulDiv(m_rcVideo.Height(), s.nBDRemotePosY, 1000);
		SetWindowPos(nullptr, std::max((int)m_rcVideo.left, x), std::max((int)m_rcVideo.top, y), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	}
}

void CBDRemotePanel::OnPaint()
{
	// content is pushed explicitly by Compose()/UpdateLayeredWindow, not drawn on WM_PAINT; just
	// validate the update region so the system doesn't keep re-posting WM_PAINT for this window
	CPaintDC dc(this);
}

BOOL CBDRemotePanel::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

int CBDRemotePanel::OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message)
{
	return MA_NOACTIVATE;   // keyboard focus stays in the player
}

void CBDRemotePanel::OnMouseMove(UINT nFlags, CPoint point)
{
	if (m_bDragging) {
		CPoint pt;
		::GetCursorPos(&pt);
		int x = pt.x - m_ptDrag.x;
		int y = pt.y - m_ptDrag.y;
		if (!m_rcVideo.IsRectEmpty()) {
			x = std::clamp(x, (int)m_rcVideo.left, std::max((int)m_rcVideo.left, (int)m_rcVideo.right - (int)m_size.cx));
			y = std::clamp(y, (int)m_rcVideo.top, std::max((int)m_rcVideo.top, (int)m_rcVideo.bottom - (int)m_size.cy));
		}
		SetWindowPos(nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		return;
	}

	if (!m_bTracking) {
		TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_hWnd, 0 };
		m_bTracking = !!::TrackMouseEvent(&tme);
	}
	const int hot = HitTest(point);
	if (hot != m_hot) {
		m_hot = hot;
		Redraw();
	}
}

void CBDRemotePanel::OnMouseLeave()
{
	m_bTracking = false;
	if (m_hot != CMD_NONE && !m_bDragging) {
		m_hot = CMD_NONE;
		Redraw();
	}
}

void CBDRemotePanel::OnLButtonDown(UINT nFlags, CPoint point)
{
	const int hit = HitTest(point);
	SetCapture();
	if (hit == CMD_NONE) {
		m_bDragging = true;   // drag the panel by its background
		m_ptDrag = point;
	} else {
		m_pressed = hit;
		m_hot = hit;
		Redraw();
	}
}

void CBDRemotePanel::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_bDragging) {
		m_bDragging = false;
		if (GetCapture() == this) {
			ReleaseCapture();
		}
		SavePos();
		return;
	}
	const int cmd = m_pressed;
	m_pressed = CMD_NONE;
	if (GetCapture() == this) {
		ReleaseCapture();
	}
	Redraw();
	if (cmd != CMD_NONE && HitTest(point) == cmd) {
		if (cmd == CMD_RESET) {
			ResetPos();
		}
		m_pMainFrame->BDRemoteCommand(cmd);
	}
}

void CBDRemotePanel::OnCaptureChanged(CWnd* pWnd)
{
	if (m_bDragging) {
		m_bDragging = false;
		SavePos();
	}
	if (m_pressed != CMD_NONE) {
		m_pressed = CMD_NONE;
		Redraw();
	}
	__super::OnCaptureChanged(pWnd);
}

BOOL CBDRemotePanel::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (nHitTest == HTCLIENT) {
		CPoint pt;
		::GetCursorPos(&pt);
		ScreenToClient(&pt);
		::SetCursor(::LoadCursorW(nullptr, (m_bDragging || HitTest(pt) == CMD_NONE) ? IDC_SIZEALL : IDC_HAND));
		return TRUE;
	}
	return __super::OnSetCursor(pWnd, nHitTest, message);
}
