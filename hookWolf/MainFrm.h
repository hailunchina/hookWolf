#pragma once
#include "ModernButton.h"
#include "ModernEdit.h"
#include "ModernListCtrl.h"
#include "base_modules/base_modules.h"
#include "tools/tools.h"
#include "tools/utils.h"
#include "base_modules/rt_module.h"
#include <thread>
#include <mutex>

class CMainFrame : public CFrameWnd
{
public:
	CMainFrame();
	virtual ~CMainFrame();

protected:
	DECLARE_MESSAGE_MAP()

public:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnPaint();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnClose();
	afx_msg void OnBtnStartScan();
	afx_msg void OnBtnStopScan();
	afx_msg void OnTimer(UINT_PTR nIDEvent);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg LRESULT OnLogMessage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnProgressMessage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnProgressPosMessage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnScanCompleteMessage(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnHookResultMessage(WPARAM wParam, LPARAM lParam);

private:
	void InitializeControls();
	void UpdateLayout();
	void AddLog(const CString& text, COLORREF color = RGB(200, 200, 200));
	void AddHookResult(const CString& type, const CString& module, const CString& function, const CString& patchAddr, const CString& originalAddr);
	void StartScanThread();
	void ScanProcess();
	void StopScan();
	static void HookCallback(void* context, const char* type, const char* module, const char* function, uintptr_t patchAddr, uintptr_t originalAddr);

	// 控件
	CStatic m_staticTitle;
	CStatic m_staticProcessName;
	CModernEdit m_editProcessName;
	CModernButton m_btnStartScan;
	CModernButton m_btnStopScan;
	CStatic m_staticLog;
	CModernListCtrl m_listLog;
	CStatic m_staticResults;
	CModernListCtrl m_listResults;
	CProgressCtrl m_progressScan;

	// 扫描相关
	std::thread m_scanThread;
	std::mutex m_logMutex;
	bool m_bScanning;
	bool m_bStopScan;

	// 颜色和字体
	CFont m_fontTitle;
	CFont m_fontNormal;
	CFont m_fontBold;
	COLORREF m_clrBackground;
	COLORREF m_clrText;
	COLORREF m_clrAccent;

	// 窗口大小
	int m_nMinWidth;
	int m_nMinHeight;
};

