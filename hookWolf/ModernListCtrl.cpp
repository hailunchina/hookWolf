#include "pch.h"
#include "framework.h"
#include "ModernListCtrl.h"

IMPLEMENT_DYNAMIC(CModernListCtrl, CListCtrl)

BEGIN_MESSAGE_MAP(CModernListCtrl, CListCtrl)
	ON_WM_PAINT()
	ON_WM_ERASEBKGND()
	ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, &CModernListCtrl::OnCustomDraw)
END_MESSAGE_MAP()

CModernListCtrl::CModernListCtrl()
	: m_clrBackground(RGB(45, 45, 45))
	, m_clrText(RGB(255, 255, 255))
	, m_clrHeaderBg(RGB(50, 50, 50))
	, m_clrHeaderText(RGB(255, 255, 255))
	, m_clrRowBg(RGB(45, 45, 45))
	, m_clrRowAltBg(RGB(50, 50, 50))
{
}

CModernListCtrl::~CModernListCtrl()
{
}

void CModernListCtrl::OnPaint()
{
	// 直接调用默认绘制，让系统处理
	Default();
}

BOOL CModernListCtrl::OnEraseBkgnd(CDC* pDC)
{
	return TRUE;
}

void CModernListCtrl::OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMCUSTOMDRAW pNMCD = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
	*pResult = CDRF_DODEFAULT;

	switch (pNMCD->dwDrawStage)
	{
	case CDDS_PREPAINT:
		*pResult = CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
		break;

	case CDDS_ITEMPREPAINT:
	{
		int nItem = (int)pNMCD->dwItemSpec;
		if (nItem >= 0 && nItem < GetItemCount())
		{
			COLORREF clrBg = (nItem % 2 == 0) ? m_clrRowBg : m_clrRowAltBg;
			COLORREF clrText = m_clrText;

			// 获取自定义颜色
			DWORD_PTR dwData = GetItemData(nItem);
			if (dwData != 0)
			{
				clrText = (COLORREF)dwData;
			}

			CDC* pDC = CDC::FromHandle(pNMCD->hdc);
			pDC->SetTextColor(clrText);
			pDC->SetBkColor(clrBg);

			*pResult = CDRF_DODEFAULT;
		}
		break;
	}

	case CDDS_ITEMPOSTPAINT:
		*pResult = CDRF_DODEFAULT;
		break;
	}
}

void CModernListCtrl::OnNMCustomdraw(NMHDR* pNMHDR, LRESULT* pResult)
{
	OnCustomDraw(pNMHDR, pResult);
}

