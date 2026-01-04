#pragma once

class CModernButton : public CButton
{
	DECLARE_DYNAMIC(CModernButton)

public:
	CModernButton();
	virtual ~CModernButton();

protected:
	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnPaint();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg LRESULT OnMouseLeave(WPARAM wParam, LPARAM lParam);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);

private:
	bool m_bHover;
	bool m_bPressed;
	COLORREF m_clrNormal;
	COLORREF m_clrHover;
	COLORREF m_clrPressed;
	COLORREF m_clrText;
	COLORREF m_clrBorder;
};

