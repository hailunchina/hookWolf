#include "pch.h"
#include "framework.h"
#include "ModernButton.h"

IMPLEMENT_DYNAMIC(CModernButton, CButton)

BEGIN_MESSAGE_MAP(CModernButton, CButton)
	ON_WM_PAINT()
	ON_WM_MOUSEMOVE()
	ON_MESSAGE(WM_MOUSELEAVE, &CModernButton::OnMouseLeave)
	ON_WM_ERASEBKGND()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
END_MESSAGE_MAP()

CModernButton::CModernButton()
	: m_bHover(false)
	, m_bPressed(false)
	, m_clrNormal(RGB(0, 120, 215))
	, m_clrHover(RGB(0, 150, 255))
	, m_clrPressed(RGB(0, 90, 175))
	, m_clrText(RGB(255, 255, 255))
	, m_clrBorder(RGB(0, 100, 200))
{
}

CModernButton::~CModernButton()
{
}

void CModernButton::OnPaint()
{
	CPaintDC dc(this);
	CRect rect;
	GetClientRect(&rect);

	// 创建内存DC
	CDC memDC;
	memDC.CreateCompatibleDC(&dc);
	CBitmap bitmap;
	bitmap.CreateCompatibleBitmap(&dc, rect.Width(), rect.Height());
	CBitmap* pOldBitmap = memDC.SelectObject(&bitmap);

	// 填充背景
	COLORREF clrBg = m_bPressed ? m_clrPressed : (m_bHover ? m_clrHover : m_clrNormal);
	CBrush brush(clrBg);
	memDC.FillRect(&rect, &brush);

	// 绘制边框
	CPen pen(PS_SOLID, 1, m_clrBorder);
	CPen* pOldPen = memDC.SelectObject(&pen);
	memDC.SelectStockObject(NULL_BRUSH);
	memDC.RoundRect(&rect, CPoint(5, 5));

	// 绘制文本
	CString strText;
	GetWindowText(strText);
	if (!strText.IsEmpty())
	{
		memDC.SetBkMode(TRANSPARENT);
		memDC.SetTextColor(m_clrText);
		CFont* pFont = GetFont();
		if (pFont)
			memDC.SelectObject(pFont);

		memDC.DrawText(strText, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	}

	// 复制到屏幕
	dc.BitBlt(0, 0, rect.Width(), rect.Height(), &memDC, 0, 0, SRCCOPY);

	memDC.SelectObject(pOldPen);
	memDC.SelectObject(pOldBitmap);
}

void CModernButton::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_bHover)
	{
		m_bHover = true;
		Invalidate();

		TRACKMOUSEEVENT tme;
		tme.cbSize = sizeof(TRACKMOUSEEVENT);
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = m_hWnd;
		TrackMouseEvent(&tme);
	}

	CButton::OnMouseMove(nFlags, point);
}

LRESULT CModernButton::OnMouseLeave(WPARAM wParam, LPARAM lParam)
{
	m_bHover = false;
	Invalidate();
	return 0;
}

BOOL CModernButton::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

void CModernButton::OnLButtonDown(UINT nFlags, CPoint point)
{
	m_bPressed = true;
	Invalidate();
	CButton::OnLButtonDown(nFlags, point);
}

void CModernButton::OnLButtonUp(UINT nFlags, CPoint point)
{
	m_bPressed = false;
	Invalidate();
	CButton::OnLButtonUp(nFlags, point);
}

