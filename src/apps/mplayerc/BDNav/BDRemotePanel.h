/*
 * BDRemotePanel.h - BDMenu: on-screen remote control panel for BD-J discs
 * (BD-J menus usually ignore the mouse: the panel sends remote control keys to the disc).
 * License: GPLv3 (same as MPC-BE)
 */

#pragma once

#include <vector>

class CMainFrame;

// UI texts of the BDMenu remote panel (Simplified / Traditional Chinese or English, by UI language)
enum {
	BDREMOTE_TXT_OK = 0,
	BDREMOTE_TXT_POPUP,
	BDREMOTE_TXT_MENU,
	BDREMOTE_TXT_TIP_ON,
	BDREMOTE_TXT_TIP_OFF,
	BDREMOTE_TXT_TIP_NA,
	BDREMOTE_TXT_CLOSE,
};
CString BDRemoteText(int id);

class CBDRemotePanel : public CWnd
{
public:
	enum : int {
		CMD_NONE = -1,
		CMD_LEFT = 0,
		CMD_UP,
		CMD_DOWN,
		CMD_RIGHT,
		CMD_OK,
		CMD_POPUP,
		CMD_MENU,
		CMD_RED,
		CMD_GREEN,
		CMD_YELLOW,
		CMD_BLUE,
		CMD_RESET,   // back to the default position (top centre)
		CMD_CLOSE,
	};

	CBDRemotePanel(CMainFrame* pMainFrame) : m_pMainFrame(pMainFrame) {}

	bool CreatePanel();
	// rcVideo: visible video area in screen coordinates. Size follows the video height,
	// position = saved relative position (AppSettings nBDRemotePosX/Y, permille of the video area).
	void Place(const CRect& rcVideo);
	bool IsDragging() const { return m_bDragging; }
	bool IsCursorOver() const;
	bool IsShown() const { return GetSafeHwnd() && IsWindowVisible(); }

private:
	CMainFrame* m_pMainFrame;

	struct Btn {
		int   cmd;
		CRect rc;
	};
	std::vector<Btn> m_btns;
	std::vector<int> m_dividers;   // x of the group dividers
	CSize  m_size;
	int    m_scale1000 = 0;        // layout scale * 1000 (0 = no layout yet)
	int    m_hot = CMD_NONE;
	int    m_pressed = CMD_NONE;
	bool   m_bTracking = false;
	bool   m_bDragging = false;
	CPoint m_ptDrag;               // cursor position inside the panel when the drag started
	CRect  m_rcVideo;
	CSize  m_lastVideoSize;
	CFont  m_fontLabel;            // Pop-up Menu / Top Menu text buttons only

	int  S(double v) const { return std::max(1, (int)std::lround(v * m_scale1000 / 1000.0)); }
	void Layout(int scale1000);
	int  HitTest(CPoint pt) const;
	// builds the panel's artwork (colour + an anti-aliased rounded-corner alpha mask, both
	// supersampled then HALFTONE-downscaled) and pushes it to the window via UpdateLayeredWindow.
	void Compose();
	void Redraw();
	void SavePos();
	void ResetPos();

protected:
	DECLARE_MESSAGE_MAP()

	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg int  OnMouseActivate(CWnd* pDesktopWnd, UINT nHitTest, UINT message);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnMouseLeave();
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnCaptureChanged(CWnd* pWnd);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
};
