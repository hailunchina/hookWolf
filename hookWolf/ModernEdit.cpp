#include "pch.h"
#include "framework.h"
#include "ModernEdit.h"

IMPLEMENT_DYNAMIC(CModernEdit, CEdit)

BEGIN_MESSAGE_MAP(CModernEdit, CEdit)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_WM_SETFOCUS()
	ON_WM_KILLFOCUS()
END_MESSAGE_MAP()

CModernEdit::CModernEdit()
	: m_bFocused(false)
	, m_clrBackground(RGB(50, 50, 50))
	, m_clrText(RGB(255, 255, 255))
	, m_clrBorder(RGB(100, 100, 100))
	, m_clrBorderFocused(RGB(0, 150, 255))
{
}

CModernEdit::~CModernEdit()
{
}

void CModernEdit::OnPaint()
{
	// 不在这里绘制，让默认处理
	Default();
	
	// 绘制边框
	CPaintDC dc(this);
	CRect rect;
	GetClientRect(&rect);

	CPen pen(PS_SOLID, 1, m_bFocused ? m_clrBorderFocused : m_clrBorder);
	CPen* pOldPen = dc.SelectObject(&pen);
	dc.SelectStockObject(NULL_BRUSH);
	dc.RoundRect(&rect, CPoint(3, 3));
	dc.SelectObject(pOldPen);
}

BOOL CModernEdit::OnEraseBkgnd(CDC* pDC)
{
	CRect rect;
	GetClientRect(&rect);
	CBrush brush(m_clrBackground);
	pDC->FillRect(&rect, &brush);
	return TRUE;
}

void CModernEdit::OnSetFocus(CWnd* pOldWnd)
{
	m_bFocused = true;
	Invalidate();
	CEdit::OnSetFocus(pOldWnd);
}

void CModernEdit::OnKillFocus(CWnd* pNewWnd)
{
	m_bFocused = false;
	Invalidate();
	CEdit::OnKillFocus(pNewWnd);
}

