#pragma once

class CModernEdit : public CEdit
{
	DECLARE_DYNAMIC(CModernEdit)

public:
	CModernEdit();
	virtual ~CModernEdit();

protected:
	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnKillFocus(CWnd* pNewWnd);

private:
	bool m_bFocused;
	COLORREF m_clrBackground;
	COLORREF m_clrText;
	COLORREF m_clrBorder;
	COLORREF m_clrBorderFocused;
};

