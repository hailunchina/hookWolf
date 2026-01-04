#pragma once

class CModernListCtrl : public CListCtrl
{
	DECLARE_DYNAMIC(CModernListCtrl)

public:
	CModernListCtrl();
	virtual ~CModernListCtrl();

protected:
	DECLARE_MESSAGE_MAP()

public:
	afx_msg void OnPaint();
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNMCustomdraw(NMHDR* pNMHDR, LRESULT* pResult);

private:
	COLORREF m_clrBackground;
	COLORREF m_clrText;
	COLORREF m_clrHeaderBg;
	COLORREF m_clrHeaderText;
	COLORREF m_clrRowBg;
	COLORREF m_clrRowAltBg;
};

