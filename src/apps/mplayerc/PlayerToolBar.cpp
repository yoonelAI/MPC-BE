/*
 * (C) 2003-2006 Gabest
 * (C) 2006-2025 see Authors.txt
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
#include "DSUtil/DXVAState.h"
#include "DSUtil/FileHandle.h"
#include "WicUtils.h"
#include "PlayerToolBar.h"

constexpr auto ID_GPU = 99999999;

// BDMenu: "RC" (remote control) button: round direction pad, drawn like the buttons of toolbar.svg
// (120 x 120 cell, same gradient). FILLID = "button" (normal) or "bluebtn" (panel on).
static const char* const kBDRemoteSvg =
	"<svg width=\"120\" height=\"120\" xmlns=\"http://www.w3.org/2000/svg\"><defs>"
	"<linearGradient id=\"button\" x1=\"0%\" y1=\"0%\" x2=\"0%\" y2=\"100%\">"
	"<stop offset=\"0%\" style=\"stop-color:#FFFFFF;stop-opacity:1\"/><stop offset=\"45%\" style=\"stop-color:#B4B4B4;stop-opacity:1\"/>"
	"<stop offset=\"55%\" style=\"stop-color:#B4B4B4;stop-opacity:1\"/><stop offset=\"100%\" style=\"stop-color:#FFFFFF;stop-opacity:1\"/></linearGradient>"
	"<linearGradient id=\"bluebtn\" x1=\"0%\" y1=\"0%\" x2=\"0%\" y2=\"100%\">"
	"<stop offset=\"0%\" style=\"stop-color:#E0EEFF;stop-opacity:1\"/><stop offset=\"45%\" style=\"stop-color:#3C8CFF;stop-opacity:1\"/>"
	"<stop offset=\"55%\" style=\"stop-color:#3C8CFF;stop-opacity:1\"/><stop offset=\"100%\" style=\"stop-color:#E0EEFF;stop-opacity:1\"/></linearGradient>"
	"</defs>"
	"<path fill=\"url(#FILLID)\" stroke=\"black\" stroke-width=\"1.25\" fill-rule=\"evenodd\" "
	"d=\"M60,20 a40,40 0 1,1 0,80 a40,40 0 1,1 0,-80 z M60,41 a19,19 0 1,0 0,38 a19,19 0 1,0 0,-38 z\"/>"
	"<circle cx=\"60\" cy=\"60\" r=\"13\" fill=\"url(#FILLID)\" stroke=\"black\" stroke-width=\"1.25\"/>"
	"<path fill=\"#1E1E1E\" d=\"M60,24 l8,9 h-16 z M60,96 l8,-9 h-16 z M24,60 l9,-8 v16 z M96,60 l-9,-8 v16 z\"/>"
	"</svg>";

void CPlayerToolBar::AddBDRemoteImages(bool bDark)
{
	m_nBDRemoteImgOn = m_nBDRemoteImgOff = -1;
	m_nBDRemoteImgShown = -2;

	if (!m_imgListActive.GetSafeHandle() || !m_imgListDisabled.GetSafeHandle()
			|| m_imgListActive.GetImageCount() != m_imgListDisabled.GetImageCount()) {
		return;
	}
	int cx = 0, cy = 0;
	if (!ImageList_GetIconSize(m_imgListActive.GetSafeHandle(), &cx, &cy) || cx <= 0 || cy <= 0) {
		return;
	}

	// 0 = normal, 1 = on (blue), 2 = disabled (grey, like the disabled toolbar images)
	auto make = [&](int kind) -> HBITMAP {
		CStringA svg(kBDRemoteSvg);
		svg.Replace("FILLID", kind == 1 ? "bluebtn" : "button");
		CSvgImage img;
		if (!img.Load(svg.GetBuffer())) {
			return nullptr;
		}
		int w = cx, h = cy;
		HBITMAP hbm = img.Rasterize(w, h);
		if (!hbm) {
			return nullptr;
		}
		if (w != cx || h != cy) {
			DeleteObject(hbm);
			return nullptr;
		}
		std::vector<BYTE> bits((size_t)w * h * 4);
		if (GetBitmapBits(hbm, (LONG)bits.size(), bits.data())) {
			for (size_t i = 0; i < bits.size(); i += 4) {
				BYTE& b = bits[i];
				BYTE& g = bits[i + 1];
				BYTE& r = bits[i + 2];
				BYTE& a = bits[i + 3];
				if (kind == 2) {
					const int l = (std::max({ r, g, b }) + std::min({ r, g, b })) / 2;
					const BYTE v = (BYTE)std::min(255, (int)std::lround(l * 0.55));
					r = g = b = bDark ? (BYTE)(v * a / 255) : v;
				}
				if (!bDark) {
					// classic toolbar: masked image list -> opaque pixels on the magenta mask colour
					if (a >= 96) {
						a = 0;
					} else {
						b = 255; g = 0; r = 255; a = 0;
					}
				}
			}
			SetBitmapBits(hbm, (DWORD)bits.size(), bits.data());
		}
		return hbm;
	};

	HBITMAP hOn  = make(1);
	HBITMAP hOff = make(0);
	HBITMAP hDis = make(2);

	if (hOn && hOff && hDis) {
		const int base = m_imgListActive.GetImageCount();
		auto add = [&](CImageList& il, HBITMAP hbm) {
			return bDark ? ImageList_Add(il.GetSafeHandle(), hbm, nullptr) : ImageList_AddMasked(il.GetSafeHandle(), hbm, RGB(255, 0, 255));
		};
		const int a = add(m_imgListActive, hOn);
		const int b = add(m_imgListActive, hOff);
		const int c = add(m_imgListDisabled, hDis);
		const int d = add(m_imgListDisabled, hDis);
		if (a == base && b == base + 1 && c == base && d == base + 1) {
			m_nBDRemoteImgOn  = a;
			m_nBDRemoteImgOff = b;
		}
	}
	for (HBITMAP h : { hOn, hOff, hDis }) {
		if (h) {
			DeleteObject(h);
		}
	}
}

void CPlayerToolBar::UpdateBDRemoteButton()
{
	if (!GetSafeHwnd()) {
		return;
	}
	const int img = AfxGetAppSettings().bBDRemotePanel ? m_nBDRemoteImgOn : m_nBDRemoteImgOff;
	if (img < 0 || img == m_nBDRemoteImgShown) {
		return;
	}
	TBBUTTONINFOW bi = { sizeof(bi), TBIF_IMAGE };
	bi.iImage = img;
	if (GetToolBarCtrl().SetButtonInfo(ID_NAVIGATE_BDREMOTE, &bi)) {
		m_nBDRemoteImgShown = img;
	}
}

// CPlayerToolBar

typedef HRESULT (__stdcall * SetWindowThemeFunct)(HWND hwnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList);

IMPLEMENT_DYNAMIC(CPlayerToolBar, CToolBar)

CPlayerToolBar::CPlayerToolBar(CMainFrame* pMainFrame)
	: m_pMainFrame(pMainFrame)
{
	bool ok = m_svgToolbar.Load(::GetProgramDir() + L"toolbar.svg");
	if (ok) {
		int w, h;
		ok = m_svgToolbar.GetOriginalSize(w, h);
		if (!ok || (w != h * 15 && w != h * 16)) {
			DLog(L"CPlayerToolBar::CPlayerToolBar() Incorrect toolbar.svg");
			m_svgToolbar.Clear();
		}
	}
}

CPlayerToolBar::~CPlayerToolBar()
{
	if (m_hGPUIcon) {
		DestroyIcon(m_hGPUIcon);
	}
}

struct HLS {
	double H, L, S;

	HLS(const RGBQUAD& rgb) {
		double R = rgb.rgbRed / 255.0;
		double G = rgb.rgbGreen / 255.0;
		double B = rgb.rgbBlue / 255.0;
		double max = std::max({ R, G, B });
		double min = std::min({ R, G, B });

		L = (max + min) / 2.0;

		if (max == min) {
			S = H = 0.0;
		} else {
			double d = max - min;

			S = (L < 0.5) ? (d / (max + min)) : (d / (2.0 - max - min));

			if (R == max) {
				H = (G - B) / d;
			} else if (G == max) {
				H = 2.0 + (B - R) / d;
			} else { // if (B == max)
				H = 4.0 + (R - G) / d;
			}
			H /= 6.0;
			if (H < 0.0) {
				H += 1.0;
			}
		}
	}

	RGBQUAD toRGBQUAD() {
		RGBQUAD rgb;
		rgb.rgbReserved = 255;

		if (S == 0.0) {
			rgb.rgbRed = rgb.rgbGreen = rgb.rgbBlue = BYTE(L * 255);
		} else {
			auto hue2rgb = [](double p, double q, double h) {
				if (h < 0.0) {
					h += 1.0;
				} else if (h > 1.0) {
					h -= 1.0;
				}

				if (h < 1.0 / 6.0) {
					return p + (q - p) * 6.0 * h;
				} else if (h < 0.5) {
					return q;
				} else if (h < 2.0 / 3.0) {
					return p + (q - p) * (2.0 / 3.0 - h) * 6.0;
				}
				return p;
			};

			double q = (L < 0.5) ? (L * (1 + S)) : (L + S - L * S);
			double p = 2 * L - q;

			rgb.rgbRed = BYTE(hue2rgb(p, q, H + 1.0 / 3.0) * 255);
			rgb.rgbGreen = BYTE(hue2rgb(p, q, H) * 255);
			rgb.rgbBlue = BYTE(hue2rgb(p, q, H - 1.0 / 3.0) * 255);
		}

		return rgb;
	}
};

void CPlayerToolBar::SwitchTheme()
{
	CAppSettings& s = AfxGetAppSettings();

	CToolBarCtrl& tb = GetToolBarCtrl();
	m_nButtonHeight = 16;

	if (m_imgListActive.GetSafeHandle()) {
		m_imgListActive.DeleteImageList();
	}

	if (m_imgListDisabled.GetSafeHandle()) {
		m_imgListDisabled.DeleteImageList();
	}

	if (m_nUseDarkTheme != (int)s.bUseDarkTheme) {
		VERIFY(LoadToolBar(IDB_PLAYERTOOLBAR));

		ModifyStyleEx(WS_EX_LAYOUTRTL, WS_EX_NOINHERITLAYOUT);

		tb.SetExtendedStyle(TBSTYLE_EX_DRAWDDARROWS);
		tb.DeleteButton(1);
		tb.DeleteButton(tb.GetButtonCount() - 1);
		tb.DeleteButton(tb.GetButtonCount() - 1);

		SetMute(s.fMute);

		// BDMenu: "RC" button after AUD / SUB (index 10)
		{
			TBBUTTON tbb = {};
			tbb.iBitmap   = I_IMAGENONE;
			tbb.idCommand = ID_NAVIGATE_BDREMOTE;
			tbb.fsStyle   = BTNS_BUTTON;
			tb.InsertButton(10, &tbb);
		}

		UINT styles[] = {
			TBBS_CHECKGROUP, TBBS_CHECKGROUP,
			TBBS_SEPARATOR,
			TBBS_BUTTON, TBBS_BUTTON, TBBS_BUTTON, TBBS_BUTTON,
			TBBS_SEPARATOR,
			TBBS_BUTTON,
			TBBS_BUTTON,
			TBBS_BUTTON, // BDMenu "RC"
			TBBS_SEPARATOR,
			TBBS_SEPARATOR,
			TBBS_CHECKBOX,
		};

		for (unsigned i = 0; i < std::size(styles); i++) {
			SetButtonStyle(i, styles[i] | TBBS_DISABLED);
		}

		m_nUseDarkTheme = (int)s.bUseDarkTheme;
	}

	if (HMODULE h = LoadLibraryW(L"uxtheme.dll")) {
		SetWindowThemeFunct pfSetWindowTheme = (SetWindowThemeFunct)GetProcAddress(h, "SetWindowTheme");

		if (pfSetWindowTheme) {
			if (s.bUseDarkTheme) {
				pfSetWindowTheme(m_hWnd, L" ", L" ");
			} else {
				pfSetWindowTheme(m_hWnd, L"Explorer", nullptr);
			}
		}

		FreeLibrary(h);
	}

	if (s.bUseDarkTheme) {
		COLORSCHEME cs = { sizeof(COLORSCHEME) };
		cs.clrBtnHighlight = 0x0046413c;
		cs.clrBtnShadow    = 0x0037322d;

		tb.SetColorScheme(&cs);
		tb.SetIndent(5);
	} else {
		COLORSCHEME cs = { sizeof(COLORSCHEME) };
		cs.clrBtnHighlight = GetSysColor(COLOR_BTNFACE);
		cs.clrBtnShadow    = GetSysColor(COLOR_BTNSHADOW);

		tb.SetColorScheme(&cs);
		tb.SetIndent(0);
	}

	HRESULT hr = E_FAIL;
	HBITMAP hBitmap = nullptr;
	UINT width, height;

	// load toolbar image
	if (s.bUseDarkTheme && m_svgToolbar.IsLoad()) {
		int w = 0;
		int h = m_pMainFrame->ScaleY(s.iToolbarSize);
		hBitmap = m_svgToolbar.Rasterize(w, h);
		if (hBitmap) {
			hr = S_OK;
			width = w;
			height = h;
		}
	}

	if (!hBitmap) {
		CComPtr<IWICBitmap> pBitmap;
		// don't use premultiplied alpha here
		hr = WicLoadImage(&pBitmap, false, (::GetProgramDir() + L"toolbar.png").GetString());
		if (SUCCEEDED(hr)) {
			hr = pBitmap->GetSize(&width, &height);
			if (width != height * 15 && width != height * 16) {
				hr = E_INVALIDARG;
			}
		}
		if (SUCCEEDED(hr)) {
			hr = WicCreateHBitmap(hBitmap, pBitmap);
		}
		pBitmap.Release();

		if (FAILED(hr) && s.bUseDarkTheme) {
			bool ok = m_svgToolbar.Load(IDF_SVG_TOOLBAR);
			if (ok) {
				int w = 0;
				int h = m_pMainFrame->ScaleY(s.iToolbarSize);
				hBitmap = m_svgToolbar.Rasterize(w, h);
				if (hBitmap) {
					hr = S_OK;
					width = w;
					height = h;
				}
			}
		}
	}

	if (SUCCEEDED(hr)) {
		CBitmap bmp;
		bmp.Attach(hBitmap);

		SetSizes({ (LONG)height + 7, (LONG)height + 6 }, SIZE{ (LONG)height, (LONG)height });
		VERIFY(m_imgListActive.Create(height, height, ILC_COLOR32 | ILC_MASK, 1, 0));
		VERIFY(m_imgListActive.Add(&bmp, nullptr) != -1);

		m_nButtonHeight = height;

		const UINT bitmapsize = width * height * 4;

		BYTE* bmpBuffer = (BYTE*)GlobalAlloc(GMEM_FIXED, bitmapsize);
		if (bmpBuffer) {
			DWORD dwValue = bmp.GetBitmapBits(bitmapsize, bmpBuffer);
			if (dwValue) {
				auto adjustBrightness = [](BYTE c, double p) {
					int cAdjusted;
					if (c == 0 && p > 1.0) {
						cAdjusted = std::lround((p - 1.0) * 255);
					} else {
						cAdjusted = std::lround(c * p);
					}

					return BYTE(std::min(cAdjusted, 255));
				};

				BYTE* bits = bmpBuffer;
				for (UINT y = 0; y < height; y++, bits += width*4) {
					RGBQUAD* p = reinterpret_cast<RGBQUAD*>(bits);
					for (UINT x = 0; x < width; x++) {
						HLS hls(p[x]);
						hls.S = 0.0; // Make the color gray

						RGBQUAD rgb = hls.toRGBQUAD();
						p[x].rgbRed = BYTE(adjustBrightness(rgb.rgbRed, 0.55) * p[x].rgbReserved / 255);
						p[x].rgbGreen = BYTE(adjustBrightness(rgb.rgbGreen, 0.55) * p[x].rgbReserved / 255);
						p[x].rgbBlue = BYTE(adjustBrightness(rgb.rgbBlue, 0.55) * p[x].rgbReserved / 255);
					}
				}

				CBitmap bmpDisabled;
				bmpDisabled.CreateBitmap(width, height, 1, 32, bmpBuffer);

				VERIFY(m_imgListDisabled.Create(height, height, ILC_COLOR32 | ILC_MASK, 1, 0));
				VERIFY(m_imgListDisabled.Add(&bmpDisabled, nullptr) != 1);
			}

			GlobalFree((HGLOBAL)bmpBuffer);
		}

		DeleteObject(hBitmap);
		hBitmap = nullptr;
	}

	// load GPU/DXVA indicator
	if (s.bUseDarkTheme) {
		if (m_hGPUIcon) {
			DestroyIcon(m_hGPUIcon);
			m_hGPUIcon = nullptr;
		}
		m_nGPUIconWidth = m_nGPUIconHeight = 0;

		if (m_imgListActive.GetImageCount() == 16) {
			m_hGPUIcon = m_imgListActive.ExtractIconW(15);
			m_nGPUIconWidth = height;
			m_nGPUIconHeight = height;
		}
		else {
			CSvgImage svgImage;
			if (svgImage.Load(IDF_SVG_GPU_INDICATOR)) {
				int w = 0;
				int h = height;
				hBitmap = svgImage.Rasterize(w, h);
				if (hBitmap) {
					CImageList imgListDXVAIcon;
					imgListDXVAIcon.Create(w, h, ILC_COLOR32 | ILC_MASK, 1, 0);
					ImageList_Add(imgListDXVAIcon.GetSafeHandle(), hBitmap, nullptr);

					m_hGPUIcon = imgListDXVAIcon.ExtractIconW(0);
					m_nGPUIconWidth = w;
					m_nGPUIconHeight = h;

					DeleteObject(hBitmap);
				}
			}
		}
	}

	if (!s.bUseDarkTheme && !m_imgListActive.GetSafeHandle()) {
		static COLORMAP cmActive[] = {
			0x00c0c0c0, 0x00ff00ff //background = transparency mask
		};

		static COLORMAP cmDisabled[] = {
			0x00000000, 0x00A0A0A0, //button_face -> black to gray
			0x00c0c0c0, 0x00ff00ff  //background = transparency mask
		};

		auto CreateImageList = [](CImageList& imageList, LPCOLORMAP colorMap, const int mapSize) {
			CBitmap bm;
			VERIFY(bm.LoadMappedBitmap(IDB_PLAYERTOOLBAR, CMB_MASKED, colorMap, mapSize));
			BITMAP bmInfo;
			VERIFY(bm.GetBitmap(&bmInfo));
			VERIFY(imageList.Create(bmInfo.bmHeight, bmInfo.bmHeight, bmInfo.bmBitsPixel | ILC_MASK, 1, 0));
			VERIFY(imageList.Add(&bm, RGB(255, 0, 255)) != -1);
		};

		CreateImageList(m_imgListActive, cmActive, std::size(cmActive));
		CreateImageList(m_imgListDisabled, cmDisabled, std::size(cmDisabled));
	}

	AddBDRemoteImages(s.bUseDarkTheme);

	tb.SetImageList(&m_imgListActive);
	tb.SetDisabledImageList(&m_imgListDisabled);
	UpdateBDRemoteButton();

	if (::IsWindow(m_volctrl.GetSafeHwnd())) {
		m_volctrl.Invalidate();
	}

	OAFilterState fs = m_pMainFrame->GetMediaState();

	TBBUTTONINFOW bi;
	bi.cbSize = sizeof(bi);
	bi.dwMask = TBIF_IMAGE;

	if (fs == State_Running) {
		bi.iImage = 1;
	} else {
		bi.iImage = 0;
	}

	tb.SetButtonInfo(ID_PLAY_PLAY, &bi);
}

BOOL CPlayerToolBar::Create(CWnd* pParentWnd)
{
	VERIFY(__super::CreateEx(pParentWnd,
		   TBSTYLE_FLAT | TBSTYLE_TRANSPARENT | TBSTYLE_AUTOSIZE | TBSTYLE_CUSTOMERASE,
		   WS_CHILD | WS_VISIBLE | CBRS_ALIGN_BOTTOM | CBRS_TOOLTIPS));

	m_volctrl.Create(this);
	m_volctrl.SetRange(0, 100);

	m_nUseDarkTheme = 2; // needed for the first call SwitchTheme()
	m_bMute = false;

	SwitchTheme();
	SetColor();

	return TRUE;
}

BOOL CPlayerToolBar::PreCreateWindow(CREATESTRUCT& cs)
{
	VERIFY(__super::PreCreateWindow(cs));

	m_dwStyle &= ~CBRS_BORDER_TOP;
	m_dwStyle &= ~CBRS_BORDER_BOTTOM;

	return TRUE;
}

void CPlayerToolBar::SetMute(bool fMute)
{
	TBBUTTONINFOW bi;
	bi.cbSize = sizeof(bi);
	bi.dwMask = TBIF_IMAGE;
	bi.iImage = fMute ? 13 : 12;

	GetToolBarCtrl().SetButtonInfo(ID_VOLUME_MUTE, &bi);

	AfxGetAppSettings().fMute = fMute;
}

bool CPlayerToolBar::IsMuted()
{
	TBBUTTONINFOW bi;
	bi.cbSize = sizeof(bi);
	bi.dwMask = TBIF_IMAGE;

	GetToolBarCtrl().GetButtonInfo(ID_VOLUME_MUTE, &bi);

	return (bi.iImage == 13);
}

int CPlayerToolBar::GetVolume()
{
	int volume = m_volctrl.GetPos(), type = 0;

	if (volume < 1 && !m_bMute) {
		if (!IsMuted()) {
			type++;
		}
		m_bMute = true;
	} else if (IsMuted() && volume > 0 && m_bMute) {
		type++;
		m_bMute = false;
	}

	/*
	if (type) {
		OnVolumeMute(0);
		SendMessageW(WM_COMMAND, ID_VOLUME_MUTE);
	}
	*/

	if (IsMuted() || volume < 1) {
		volume = -10000;
	} else {
		volume = std::min((int)(4000 * log10(volume / 100.0f)), 0);
	}

	return volume;
}

int CPlayerToolBar::GetMinWidth()
{
	return m_nButtonHeight * 13 + 155 + m_nWidthIncrease;
}

void CPlayerToolBar::SetVolume(int volume)
{
	m_volctrl.SetPosInternal(volume);
}

void CPlayerToolBar::ScaleToolbar()
{
	if (AfxGetAppSettings().bUseDarkTheme) {
		m_volctrl.m_nUseDarkTheme = 1;

		m_nUseDarkTheme = 2;
		SwitchTheme();

		OnInitialUpdate();
	}
}

void CPlayerToolBar::SetColor()
{
	const auto& s = AfxGetAppSettings();
	if (s.bUseDarkTheme) {
		int R, G, B;

		if (m_pMainFrame->m_BackGroundGradient.Size()) {
			ThemeRGB(s.nThemeRed, s.nThemeGreen, s.nThemeBlue, m_crBackground.R, m_crBackground.G, m_crBackground.B);
		} else {
			ThemeRGB(50, 55, 60, R, G, B);
			tvBackground[0] = { 0, 0, COLOR16(R * 256), COLOR16(G * 256), COLOR16(B * 256), 255 * 256 };
			ThemeRGB(20, 25, 30, R, G, B);
			tvBackground[1] = { 0, 0, COLOR16(R * 256), COLOR16(G * 256), COLOR16(B * 256), 255 * 256 };
		}

		m_penFrHot.DeleteObject();
		m_penFrHot.CreatePen(PS_SOLID, 0, 0x00E9E9E9);
	}
}

BEGIN_MESSAGE_MAP(CPlayerToolBar, CToolBar)
	ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, OnCustomDraw)
	ON_WM_SIZE()
	ON_MESSAGE_VOID(WM_INITIALUPDATE, OnInitialUpdate)
	ON_COMMAND_EX(ID_VOLUME_MUTE, OnVolumeMute)
	ON_UPDATE_COMMAND_UI(ID_VOLUME_MUTE, OnUpdateVolumeMute)

	ON_COMMAND_EX(ID_PLAY_PAUSE, OnPause)
	ON_COMMAND_EX(ID_PLAY_PLAY, OnPlay)
	ON_COMMAND_EX(ID_PLAY_STOP, OnStop)
	ON_COMMAND_EX(ID_FILE_CLOSEMEDIA, OnStop)

	ON_COMMAND_EX(ID_VOLUME_UP, OnVolumeUp)
	ON_COMMAND_EX(ID_VOLUME_DOWN, OnVolumeDown)

	ON_WM_NCPAINT()
	ON_WM_LBUTTONDOWN()
	ON_WM_RBUTTONDOWN()
	ON_NOTIFY_EX_RANGE(TTN_NEEDTEXTW, 0, 0xFFFF, OnToolTipNotify)
	ON_WM_MOUSEMOVE()

	ON_UPDATE_COMMAND_UI(ID_NAVIGATE_AUDIO, OnUpdateAudio)
	ON_UPDATE_COMMAND_UI(ID_NAVIGATE_SUBTITLES, OnUpdateSubtitle)
END_MESSAGE_MAP()

// CPlayerToolBar message handlers

void CPlayerToolBar::OnUpdateAudio(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(m_bAudioEnable);
}

void CPlayerToolBar::OnUpdateSubtitle(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(m_bSubtitleEnable);
}

void CPlayerToolBar::OnCustomDraw(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMTBCUSTOMDRAW pTBCD = reinterpret_cast<LPNMTBCUSTOMDRAW>(pNMHDR);
	LRESULT lr = CDRF_DODEFAULT;

	const auto& s = AfxGetAppSettings();
	const auto bGPUIconShow = (m_pMainFrame->GetMediaState() != -1) && DXVAState::GetState() && m_hGPUIcon;
	if (!bGPUIconShow) {
		m_bGPUIconShow = false;
	}

	static const int sep[] = {2, 7, 11, 12};

	if (s.bUseDarkTheme) {
		GRADIENT_RECT gr = { 0, 1 };

		switch(pTBCD->nmcd.dwDrawStage)
		{
		case CDDS_PREERASE:
			m_volctrl.Invalidate();
			lr = CDRF_SKIPDEFAULT;
			break;
		case CDDS_PREPAINT: {
				CDC dc;
				dc.Attach(pTBCD->nmcd.hdc);

				CRect r;
				GetClientRect(&r);

				if (m_pMainFrame->m_BackGroundGradient.Size()) {
					m_pMainFrame->m_BackGroundGradient.Paint(&dc, r, 21, s.nThemeBrightness, m_crBackground.R, m_crBackground.G, m_crBackground.B);
				} else {
					tvBackground[0].x = r.left; tvBackground[0].y = r.top;
					tvBackground[1].x = r.right; tvBackground[1].y = r.bottom;
					dc.GradientFill(tvBackground, 2, &gr, 1, GRADIENT_FILL_RECT_V);
				}

				dc.Detach();
			}
			lr |= CDRF_NOTIFYITEMDRAW;
			break;
		case CDDS_ITEMPREPAINT:
			lr |= TBCDRF_NOETCHEDEFFECT;
			lr |= TBCDRF_NOBACKGROUND;
			lr |= TBCDRF_NOEDGES;
			lr |= TBCDRF_NOOFFSET;

			lr |= CDRF_NOTIFYPOSTPAINT;
			lr |= CDRF_NOTIFYITEMDRAW;
			break;
		case CDDS_ITEMPOSTPAINT:
			CDC dc;
			dc.Attach(pTBCD->nmcd.hdc);

			CRect r(pTBCD->nmcd.rc);

			if (CDIS_HOT == pTBCD->nmcd.uItemState || CDIS_CHECKED + CDIS_HOT == pTBCD->nmcd.uItemState) {
				const int gWidth  = 8;
				const int gHeight = 8;

				CDC memdc;
				memdc.CreateCompatibleDC(&dc);

				CBitmap *bmOld, bmGlassLike;
				bmGlassLike.CreateCompatibleBitmap(&dc, gWidth, gHeight);
				bmOld = memdc.SelectObject(&bmGlassLike);

				TRIVERTEX tv[2] = {
					{0, 0, 255 * 256, 255 * 256, 255 * 256, 255 * 256},
					{gWidth, gHeight, 0, 0, 0, 0},
				};
				memdc.GradientFill(tv, 2, &gr, 1, GRADIENT_FILL_RECT_V);

				BLENDFUNCTION bf;
				bf.AlphaFormat         = AC_SRC_ALPHA;
				bf.BlendFlags          = 0;
				bf.BlendOp             = AC_SRC_OVER;
				bf.SourceConstantAlpha = 90;

				CBrush* brushSaved = (CBrush*)dc.SelectStockObject(NULL_BRUSH);
				CPen* penSaved = dc.SelectObject(&m_penFrHot);

				dc.RoundRect(r.left + 1, r.top + 1, r.right - 2, r.bottom - 1, 6, 4);
				AlphaBlend(dc.m_hDC, r.left + 2, r.top + 2, r.Width() - 4, 0.7 * r.Height() - 2, memdc, 0, 0, gWidth, gHeight, bf);

				dc.SelectObject(&penSaved);
				dc.SelectObject(&brushSaved);

				DeleteObject(memdc.SelectObject(bmOld));
				memdc.DeleteDC();
			}

			for (size_t j = 0; j < std::size(sep); j++) {
				GetItemRect(sep[j], &r);

				if (m_pMainFrame->m_BackGroundGradient.Size()) {
					m_pMainFrame->m_BackGroundGradient.Paint(&dc, r, 21, s.nThemeBrightness, m_crBackground.R, m_crBackground.G, m_crBackground.B);
				} else {
					tvBackground[0].x = r.left; tvBackground[0].y = r.top;
					tvBackground[1].x = r.right; tvBackground[1].y = r.bottom;
					dc.GradientFill(tvBackground, 2, &gr, 1, GRADIENT_FILL_RECT_V);
				}
			}

			if (bGPUIconShow) {
				CRect rSub;
				GetItemRect(11, &rSub);

				CRect rVolume;
				GetItemRect(13, &rVolume);

				m_bGPUIconShow = false;
				m_GPUIconRect.SetRectEmpty();

				if (rSub.right < rVolume.left - m_nGPUIconWidth) {
					m_bGPUIconShow = true;

					const int xLeft = rVolume.left - 8 - m_nGPUIconWidth;
					const int yTop  = r.CenterPoint().y - (m_nGPUIconHeight / 2);
					m_GPUIconRect.SetRect(xLeft, yTop, xLeft + m_nGPUIconWidth, yTop + m_nGPUIconHeight);

					DrawIconEx(dc.m_hDC, xLeft, yTop, m_hGPUIcon, 0, 0, 0, nullptr, DI_NORMAL);
				}
			}

			dc.Detach();

			lr |= CDRF_SKIPDEFAULT;
			break;
		}
	} else {
		switch(pTBCD->nmcd.dwDrawStage)
		{
		case CDDS_PREERASE:
			m_volctrl.Invalidate();
			lr = CDRF_SKIPDEFAULT;
			break;
		case CDDS_PREPAINT: {
				CDC dc;
				dc.Attach(pTBCD->nmcd.hdc);
				CRect r;
				GetClientRect(&r);
				dc.FillSolidRect(r, GetSysColor(COLOR_BTNFACE));
				dc.Detach();
			}
			lr |= CDRF_NOTIFYITEMDRAW;
			break;
		case CDDS_ITEMPREPAINT:
			lr |= CDRF_NOTIFYPOSTPAINT;
			lr |= CDRF_NOTIFYITEMDRAW;
			break;
		case CDDS_ITEMPOSTPAINT:
			CDC dc;
			dc.Attach(pTBCD->nmcd.hdc);
			CRect r;

			for (size_t j = 0; j < std::size(sep); j++) {
				GetItemRect(sep[j], &r);
				dc.FillSolidRect(r, GetSysColor(COLOR_BTNFACE));
			}

			dc.Detach();

			lr |= CDRF_SKIPDEFAULT;
			break;
		}
	}

	*pResult = lr;
}

void CPlayerToolBar::OnSize(UINT nType, int cx, int cy)
{
	__super::OnSize(nType, cx, cy);

	OnInitialUpdate();
}

void CPlayerToolBar::OnInitialUpdate()
{
	if (!::IsWindow(m_volctrl.m_hWnd)) {
		return;
	}

	m_nWidthIncrease = 0;

	CRect r, br, vr2;

	GetClientRect(&r);
	br = GetBorders();

	const int offset_right = 6;
	int offset = 60;
	if (AfxGetAppSettings().bUseDarkTheme) {
		if (r.Height() > 30) {
			offset = (60 + offset_right) * r.Height() / 30 - offset_right;
			m_nWidthIncrease = offset - 60;
		}
		vr2.SetRect(r.right + br.right - offset, r.top, r.right + br.right + offset_right, r.bottom);
	} else {
		vr2.SetRect(r.right + br.right - offset, r.bottom - 25, r.right + br.right + offset_right, r.bottom);
	}

	if (m_nUseDarkTheme != (int)AfxGetAppSettings().bUseDarkTheme) {
		SwitchTheme();
	}

	m_volctrl.MoveWindow(vr2);

	SetButtonInfo(7, GetItemID(7), TBBS_SEPARATOR | TBBS_DISABLED, 48);
	CRect r11, r13;
	GetItemRect(11, &r11);
	GetItemRect(13, &r13);
	SetButtonInfo(12, GetItemID(12), TBBS_SEPARATOR | TBBS_DISABLED, vr2.left - r11.right - r13.Width());
}

BOOL CPlayerToolBar::OnVolumeMute(UINT nID)
{
	SetMute(!IsMuted());

	if (::IsWindow(m_volctrl.GetSafeHwnd())) {
		m_volctrl.Invalidate();
	}

	return FALSE;
}

void CPlayerToolBar::OnUpdateVolumeMute(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(true);
	pCmdUI->SetCheck(IsMuted());
}

BOOL CPlayerToolBar::OnVolumeUp(UINT nID)
{
	m_volctrl.IncreaseVolume();

	return FALSE;
}

BOOL CPlayerToolBar::OnVolumeDown(UINT nID)
{
	m_volctrl.DecreaseVolume();

	return FALSE;
}

void CPlayerToolBar::OnNcPaint()
{
	CRect	wr, cr;
	CDC*	pDC = CDC::FromHandle(::GetWindowDC(m_hWnd));

	GetClientRect(&cr);
	ClientToScreen(&cr);
	GetWindowRect(&wr);

	cr.OffsetRect(-wr.left, -wr.top);
	wr.OffsetRect(-wr.left, -wr.top);

	pDC->ExcludeClipRect(&cr);

	if (!AfxGetAppSettings().bUseDarkTheme) {
		pDC->FillSolidRect(wr, GetSysColor(COLOR_BTNFACE));
	}

	::ReleaseDC(m_hWnd, pDC->m_hDC);
}

void CPlayerToolBar::OnMouseMove(UINT nFlags, CPoint point)
{
	int i = getHitButtonIdx(point);

	if (i == -1 || (GetButtonStyle(i) & (TBBS_SEPARATOR | TBBS_DISABLED))) {
	} else {
		if (i > 11 || i < 2 || i == 6 || (i < 11 && (m_pMainFrame->IsSomethingLoaded() || m_pMainFrame->IsD3DFullScreenMode()))) {
			::SetCursor(AfxGetApp()->LoadStandardCursor(IDC_HAND));
		}
	}

	__super::OnMouseMove(nFlags, point);
}

BOOL CPlayerToolBar::OnPlay(UINT nID)
{
	OAFilterState fs	= m_pMainFrame->GetMediaState();
	CToolBarCtrl& tb	= GetToolBarCtrl();

	TBBUTTONINFOW bi;
	bi.cbSize = sizeof(bi);
	bi.dwMask = TBIF_IMAGE;

	tb.GetButtonInfo(ID_PLAY_PLAY, &bi);

	if (!bi.iImage) {
		bi.iImage = 1;
	} else {
		bi.iImage = (fs == State_Paused || fs == State_Stopped) ? 1 : 0;
	}

	tb.SetButtonInfo(ID_PLAY_PLAY, &bi);

	return FALSE;
}

BOOL CPlayerToolBar::OnStop(UINT nID)
{
	TBBUTTONINFOW bi;
	bi.cbSize = sizeof(bi);
	bi.dwMask = TBIF_IMAGE;
	bi.iImage = 0;

	GetToolBarCtrl().SetButtonInfo(ID_PLAY_PLAY, &bi);

	return FALSE;
}

BOOL CPlayerToolBar::OnPause(UINT nID)
{
	OAFilterState fs = m_pMainFrame->GetMediaState();

	TBBUTTONINFOW bi;
	bi.cbSize = sizeof(bi);
	bi.dwMask = TBIF_IMAGE;
	bi.iImage = (fs == State_Paused) ? 1 : 0;

	GetToolBarCtrl().SetButtonInfo(ID_PLAY_PLAY, &bi);

	return FALSE;
}

void CPlayerToolBar::OnLButtonDown(UINT nFlags, CPoint point)
{
	OAFilterState fs = m_pMainFrame->GetMediaState();
	int i = getHitButtonIdx(point);

	if (i == 0 && fs != -1) {
		m_pMainFrame->PostMessageW(WM_COMMAND, ID_PLAY_PLAYPAUSE);
	} else if (i == -1 || (GetButtonStyle(i) & (TBBS_SEPARATOR | TBBS_DISABLED))) {
		if (!m_pMainFrame->m_bFullScreen && !m_pMainFrame->IsZoomed()) {
			MapWindowPoints(m_pMainFrame, &point, 1);
			m_pMainFrame->PostMessageW(WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(point.x, point.y));
		}
	} else {
		if (i > 11 || (i < 11 && (m_pMainFrame->IsSomethingLoaded() || m_pMainFrame->IsD3DFullScreenMode()))) {
			::SetCursor(AfxGetApp()->LoadStandardCursor(IDC_HAND));
		}

		__super::OnLButtonDown(nFlags, point);
	}
}

int CPlayerToolBar::getHitButtonIdx(CPoint point)
{
	int hit = -1;
	CRect r;

	for (int i = 0, j = GetToolBarCtrl().GetButtonCount(); i < j; i++) {
		GetItemRect(i, r);

		if (r.PtInRect(point)) {
			hit = i;
			break;
		}
	}

	return hit;
}

BOOL CPlayerToolBar::OnToolTipNotify(UINT id, NMHDR* pNMHDR, LRESULT* pResult)
{
	TOOLTIPTEXTW* pTTT = (TOOLTIPTEXTW*)pNMHDR;
	static CString s_strTipText;

	switch (pNMHDR->idFrom) {
	case ID_PLAY_PLAY:
		s_strTipText = (m_pMainFrame->GetMediaState() == State_Running) ? ResStr(IDS_AG_PAUSE) : ResStr(IDS_AG_PLAY);
		break;
	case ID_PLAY_STOP:
		s_strTipText = ResStr(IDS_AG_STOP) + L" | " + ResStr(IDS_AG_CLOSE);
		break;
	case ID_PLAY_FRAMESTEP:
		s_strTipText = ResStr(IDS_AG_STEP) + L" | " + ResStr(IDS_AG_JUMP_TO);
		break;
	case ID_VOLUME_MUTE:
		{
			TBBUTTONINFOW bi = { sizeof(bi), TBIF_IMAGE };
			GetToolBarCtrl().GetButtonInfo(ID_VOLUME_MUTE, &bi);

			if (bi.iImage == 12) {
				s_strTipText = ResStr(ID_VOLUME_MUTE);
			}
			else if (bi.iImage == 13) {
				s_strTipText = ResStr(ID_VOLUME_MUTE_OFF);
			}
			else if (bi.iImage == 14) {
				s_strTipText = ResStr(ID_VOLUME_MUTE_DISABLED);
			}

			int i = s_strTipText.Find('\n'); // TODO: remove it
			if (i > 0) {
				s_strTipText = s_strTipText.Left(i);
			}
		}
		break;
	case ID_FILE_OPENFILE:
		s_strTipText = ResStr(IDS_AG_OPEN_FILE) + L" | " + ResStr(IDS_RECENT_FILES);
		break;
	case ID_NAVIGATE_SKIPBACK:
		s_strTipText = ResStr(IDS_AG_PREVIOUS) + L" | " + ResStr(IDS_AG_PREVIOUS_FILE);
		break;
	case ID_NAVIGATE_SKIPFORWARD:
		s_strTipText = ResStr(IDS_AG_NEXT) + L" | " + ResStr(IDS_AG_NEXT_FILE);
		break;
	case ID_NAVIGATE_SUBTITLES:
		s_strTipText = ResStr(IDS_AG_SUBTITLELANG) + L" | " + ResStr(IDS_AG_OPTIONS);
		break;
	case ID_NAVIGATE_AUDIO:
		s_strTipText = ResStr(IDS_AG_AUDIOLANG) + L" | " + ResStr(IDS_AG_OPTIONS);
		break;
	case ID_NAVIGATE_BDREMOTE:
		s_strTipText = !m_pMainFrame->BDRemoteAvailable() ? BDRemoteText(BDREMOTE_TXT_TIP_NA)
			: AfxGetAppSettings().bBDRemotePanel ? BDRemoteText(BDREMOTE_TXT_TIP_ON) : BDRemoteText(BDREMOTE_TXT_TIP_OFF);
		break;
	case ID_GPU:
		s_strTipText = DXVAState::GetDescription();
		break;
	default:
		return FALSE;
	}

	pTTT->lpszText = s_strTipText.GetBuffer();
	*pResult = 0;

	return TRUE;
}

void CPlayerToolBar::OnRButtonDown(UINT nFlags, CPoint point)
{
	int Idx = getHitButtonIdx(point);

	if (Idx == 1) {
		m_pMainFrame->PostMessageW(WM_COMMAND, ID_FILE_CLOSEPLAYLIST);
	} else if (Idx == 3) {
		m_pMainFrame->PostMessageW(WM_COMMAND, ID_NAVIGATE_SKIPBACKFILE);
	} else if (Idx == 4) {
		m_pMainFrame->PostMessageW(WM_COMMAND, ID_NAVIGATE_SKIPFORWARDFILE);
	} else if (Idx == 5) {
		m_pMainFrame->OnMenuNavJumpTo();
	} else if (Idx == 6) {
		m_pMainFrame->OnMenuRecentFiles();
	} else if (Idx == 8) {
		m_pMainFrame->OnMenuNavAudioOptions();
	} else if (Idx == 9) {
		m_pMainFrame->OnMenuNavSubtitleOptions();
	}

	__super::OnRButtonDown(nFlags, point);
}

INT_PTR CPlayerToolBar::OnToolHitTest(CPoint point, TOOLINFO* pTI) const
{
	auto id = __super::OnToolHitTest(point, pTI);
	if (id == -1 && pTI) {
		if (m_bGPUIconShow && m_GPUIconRect.PtInRect(point)) {
			id = ID_GPU;

			pTI->hwnd     = m_hWnd;
			pTI->uId      = id;
			pTI->rect     = m_GPUIconRect;
			pTI->lpszText = LPSTR_TEXTCALLBACKW;
		}
	}

	return id;
}
