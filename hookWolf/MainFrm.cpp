#include "pch.h"
#include "framework.h"
#include "MainFrm.h"
#include "resource.h"
#include "HookCapture.h"
#include "base_modules/rt_module.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWnd)
	ON_WM_CREATE()
	ON_WM_PAINT()
	ON_WM_SIZE()
	ON_WM_CLOSE()
	ON_WM_TIMER()
	ON_WM_CTLCOLOR()
	ON_BN_CLICKED(IDC_BTN_START_SCAN, &CMainFrame::OnBtnStartScan)
	ON_BN_CLICKED(IDC_BTN_STOP_SCAN, &CMainFrame::OnBtnStopScan)
	ON_MESSAGE(WM_USER_LOG, &CMainFrame::OnLogMessage)
	ON_MESSAGE(WM_USER_PROGRESS, &CMainFrame::OnProgressMessage)
	ON_MESSAGE(WM_USER_PROGRESS_POS, &CMainFrame::OnProgressPosMessage)
	ON_MESSAGE(WM_USER_SCAN_COMPLETE, &CMainFrame::OnScanCompleteMessage)
	ON_MESSAGE(WM_USER_HOOK_RESULT, &CMainFrame::OnHookResultMessage)
END_MESSAGE_MAP()

CMainFrame::CMainFrame()
	: m_bScanning(false)
	, m_bStopScan(false)
	, m_nMinWidth(1000)
	, m_nMinHeight(700)
	, m_clrBackground(RGB(30, 30, 30))
	, m_clrText(RGB(255, 255, 255))
	, m_clrAccent(RGB(0, 150, 255))
{
}

CMainFrame::~CMainFrame()
{
	m_bStopScan = true;
	
	// 等待线程结束
	if (m_scanThread.joinable())
	{
		// 给线程一些时间完成
		for (int i = 0; i < 10 && m_bScanning; i++)
		{
			Sleep(100);
		}
	}
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	// 设置窗口样式和位置
	ModifyStyle(0, WS_OVERLAPPEDWINDOW);
	
	// 居中显示窗口
	int nScreenWidth = GetSystemMetrics(SM_CXSCREEN);
	int nScreenHeight = GetSystemMetrics(SM_CYSCREEN);
	int nX = (nScreenWidth - m_nMinWidth) / 2;
	int nY = (nScreenHeight - m_nMinHeight) / 2;
	SetWindowPos(nullptr, nX, nY, m_nMinWidth, m_nMinHeight, SWP_NOZORDER);

	// 创建字体
	m_fontTitle.CreateFont(
		24, 0, 0, 0, FW_BOLD, FALSE, FALSE, 0,
		ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Segoe UI"));

	m_fontNormal.CreateFont(
		16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, 0,
		ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Segoe UI"));

	m_fontBold.CreateFont(
		16, 0, 0, 0, FW_BOLD, FALSE, FALSE, 0,
		ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, _T("Segoe UI"));

	InitializeControls();
	UpdateLayout();

	AddLog(_T("hookWolf v1.0 - Hook检测工具"), RGB(0, 150, 255));
	AddLog(_T("请输入进程名称（例如: notepad.exe）并点击开始扫描"), RGB(200, 200, 200));
	AddLog(_T("注意: 需要管理员权限才能访问其他进程"), RGB(255, 200, 0));
	
	// 强制刷新所有控件
	Invalidate();
	UpdateWindow();

	return 0;
}

void CMainFrame::InitializeControls()
{
	CRect rect;
	GetClientRect(&rect);

	// 标题
	m_staticTitle.Create(_T("hookWolf v1.0"), WS_CHILD | WS_VISIBLE | SS_CENTER,
		CRect(0, 0, rect.Width(), 50), this);
	m_staticTitle.SetFont(&m_fontTitle);
	m_staticTitle.Invalidate();
	m_staticTitle.UpdateWindow();

	// 进程名称标签
	m_staticProcessName.Create(_T("进程名称:"), WS_CHILD | WS_VISIBLE,
		CRect(20, 60, 120, 90), this);
	m_staticProcessName.SetFont(&m_fontNormal);
	m_staticProcessName.Invalidate();
	m_staticProcessName.UpdateWindow();

	// 进程名称输入框
	m_editProcessName.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_LEFT | ES_AUTOHSCROLL,
		CRect(130, 60, rect.Width() - 200, 90), this, IDC_EDIT_PROCESS_NAME);
	m_editProcessName.SetFont(&m_fontNormal);
	m_editProcessName.SetLimitText(256);
	m_editProcessName.SetWindowText(_T("notepad.exe")); // 设置默认值用于测试
	m_editProcessName.Invalidate();
	m_editProcessName.UpdateWindow();

	// 开始扫描按钮
	m_btnStartScan.Create(_T("开始扫描"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
		CRect(rect.Width() - 180, 60, rect.Width() - 20, 90), this, IDC_BTN_START_SCAN);
	m_btnStartScan.SetFont(&m_fontBold);

	// 停止扫描按钮
	m_btnStopScan.Create(_T("停止扫描"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
		CRect(rect.Width() - 180, 60, rect.Width() - 20, 90), this, IDC_BTN_STOP_SCAN);
	m_btnStopScan.SetFont(&m_fontBold);
	m_btnStopScan.ShowWindow(SW_HIDE);
	m_btnStopScan.EnableWindow(FALSE);

	// 日志标签
	m_staticLog.Create(_T("扫描日志:"), WS_CHILD | WS_VISIBLE,
		CRect(20, 110, 200, 140), this);
	m_staticLog.SetFont(&m_fontNormal);
	m_staticLog.Invalidate();
	m_staticLog.UpdateWindow();

	// 日志列表
	m_listLog.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
		CRect(20, 140, rect.Width() / 2 - 10, rect.Height() - 80), this, IDC_LIST_LOG);
	m_listLog.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
	m_listLog.SetFont(&m_fontNormal);
	m_listLog.SetBkColor(RGB(45, 45, 45));
	m_listLog.SetTextBkColor(RGB(45, 45, 45));
	m_listLog.SetTextColor(RGB(255, 255, 255));
	m_listLog.InsertColumn(0, _T("时间"), LVCFMT_LEFT, 100);
	m_listLog.InsertColumn(1, _T("消息"), LVCFMT_LEFT, rect.Width() / 2 - 120);
	m_listLog.Invalidate();
	m_listLog.UpdateWindow();

	// Hook结果标签
	m_staticResults.Create(_T("Hook检测结果:"), WS_CHILD | WS_VISIBLE,
		CRect(rect.Width() / 2 + 10, 110, rect.Width() - 20, 140), this);
	m_staticResults.SetFont(&m_fontNormal);
	m_staticResults.Invalidate();
	m_staticResults.UpdateWindow();

	// Hook结果列表
	m_listResults.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
		CRect(rect.Width() / 2 + 10, 140, rect.Width() - 20, rect.Height() - 80), this, IDC_LIST_RESULTS);
	m_listResults.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
	m_listResults.SetFont(&m_fontNormal);
	m_listResults.SetBkColor(RGB(45, 45, 45));
	m_listResults.SetTextBkColor(RGB(45, 45, 45));
	m_listResults.SetTextColor(RGB(255, 255, 255));
	m_listResults.InsertColumn(0, _T("类型"), LVCFMT_LEFT, 80);
	m_listResults.InsertColumn(1, _T("模块"), LVCFMT_LEFT, 120);
	m_listResults.InsertColumn(2, _T("函数"), LVCFMT_LEFT, 150);
	m_listResults.InsertColumn(3, _T("Hook地址"), LVCFMT_LEFT, 120);
	m_listResults.InsertColumn(4, _T("原始地址"), LVCFMT_LEFT, 120);
	m_listResults.Invalidate();
	m_listResults.UpdateWindow();

	// 进度条 - 创建在底部，高度25像素
	int nProgressY = rect.Height() - 60;
	int nProgressHeight = 25;
	m_progressScan.Create(WS_CHILD | WS_VISIBLE | PBS_SMOOTH | WS_BORDER,
		CRect(20, nProgressY, rect.Width() - 20, nProgressY + nProgressHeight), this, IDC_PROGRESS_SCAN);
	m_progressScan.SetRange(0, 100);
	m_progressScan.SetPos(0);
	// 设置进度条颜色
	::SendMessage(m_progressScan.m_hWnd, PBM_SETBARCOLOR, 0, RGB(0, 150, 255));
	::SendMessage(m_progressScan.m_hWnd, PBM_SETBKCOLOR, 0, RGB(50, 50, 50));
	m_progressScan.ShowWindow(SW_HIDE);
	m_progressScan.Invalidate();
	m_progressScan.UpdateWindow();
}

void CMainFrame::UpdateLayout()
{
	CRect rect;
	GetClientRect(&rect);

	if (rect.Width() < m_nMinWidth || rect.Height() < m_nMinHeight)
		return;

	// 更新标题位置
	m_staticTitle.SetWindowPos(nullptr, 0, 0, rect.Width(), 50, SWP_NOZORDER);

	// 更新输入框和按钮位置
	m_editProcessName.SetWindowPos(nullptr, 130, 60, rect.Width() - 360, 30, SWP_NOZORDER);
	m_btnStartScan.SetWindowPos(nullptr, rect.Width() - 180, 60, 160, 30, SWP_NOZORDER);
	m_btnStopScan.SetWindowPos(nullptr, rect.Width() - 180, 60, 160, 30, SWP_NOZORDER);

	// 更新日志列表位置
	int nLogHeight = rect.Height() - 200;
	m_listLog.SetWindowPos(nullptr, 20, 140, rect.Width() / 2 - 30, nLogHeight, SWP_NOZORDER);
	m_listLog.SetColumnWidth(1, rect.Width() / 2 - 140);

	// 更新结果列表位置
	m_staticResults.SetWindowPos(nullptr, rect.Width() / 2 + 10, 110, rect.Width() / 2 - 30, 30, SWP_NOZORDER);
	m_listResults.SetWindowPos(nullptr, rect.Width() / 2 + 10, 140, rect.Width() / 2 - 30, nLogHeight, SWP_NOZORDER);
	m_listResults.SetColumnWidth(1, 120);
	m_listResults.SetColumnWidth(2, 150);
	m_listResults.SetColumnWidth(3, 120);
	m_listResults.SetColumnWidth(4, 120);

	// 更新进度条位置 - 确保在最上层
	int nProgressY = rect.Height() - 60;
	int nProgressHeight = 25;
	if (m_progressScan.IsWindowVisible())
	{
		m_progressScan.SetWindowPos(&CWnd::wndTop, 20, nProgressY, rect.Width() - 40, nProgressHeight, SWP_SHOWWINDOW);
		m_progressScan.Invalidate();
		m_progressScan.UpdateWindow();
	}
	else
	{
		// 即使隐藏也要更新位置，以便下次显示时位置正确
		m_progressScan.SetWindowPos(nullptr, 20, nProgressY, rect.Width() - 40, nProgressHeight, SWP_NOZORDER | SWP_HIDEWINDOW);
	}
}

void CMainFrame::OnPaint()
{
	CPaintDC dc(this);
	CRect rect;
	GetClientRect(&rect);

	// 填充背景
	CBrush brush(m_clrBackground);
	dc.FillRect(&rect, &brush);
}

void CMainFrame::OnSize(UINT nType, int cx, int cy)
{
	CFrameWnd::OnSize(nType, cx, cy);
	UpdateLayout();
}

void CMainFrame::OnClose()
{
	StopScan();
	CFrameWnd::OnClose();
}

void CMainFrame::OnBtnStartScan()
{
	CString strProcessName;
	m_editProcessName.GetWindowText(strProcessName);
	strProcessName.Trim();

	if (strProcessName.IsEmpty())
	{
		MessageBox(_T("请输入进程名称！"), _T("提示"), MB_OK | MB_ICONWARNING);
		return;
	}

	if (m_bScanning)
		return;

	m_bScanning = true;
	m_bStopScan = false;

	m_btnStartScan.ShowWindow(SW_HIDE);
	m_btnStartScan.EnableWindow(FALSE);
	m_btnStopScan.ShowWindow(SW_SHOW);
	m_btnStopScan.EnableWindow(TRUE);
	m_editProcessName.EnableWindow(FALSE);
	
	// 显示并初始化进度条
	m_progressScan.SetRange(0, 100);
	m_progressScan.SetPos(0);
	m_progressScan.ShowWindow(SW_SHOW);
	m_progressScan.SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
	m_progressScan.BringWindowToTop();
	m_progressScan.Invalidate();
	m_progressScan.UpdateWindow();
	Invalidate();
	UpdateWindow();

		m_listLog.DeleteAllItems();
		m_listResults.DeleteAllItems();

		AddLog(CString(_T("开始扫描进程: ")) + strProcessName, m_clrAccent);

		// 设置Hook回调函数
		CHookCapture::SetMainFrame(this);
		runtime::g_pHookCallback = CHookCapture::CaptureHook;

		StartScanThread();
}

void CMainFrame::OnBtnStopScan()
{
	StopScan();
}

void CMainFrame::OnTimer(UINT_PTR nIDEvent)
{
	CFrameWnd::OnTimer(nIDEvent);
}

HBRUSH CMainFrame::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CFrameWnd::OnCtlColor(pDC, pWnd, nCtlColor);

	if (pWnd == &m_staticTitle)
	{
		pDC->SetBkMode(TRANSPARENT);
		pDC->SetBkColor(m_clrBackground);
		pDC->SetTextColor(RGB(0, 150, 255)); // 亮蓝色
		return (HBRUSH)GetStockObject(NULL_BRUSH);
	}
	else if (pWnd == &m_staticProcessName || pWnd == &m_staticLog || pWnd == &m_staticResults)
	{
		pDC->SetBkMode(TRANSPARENT);
		pDC->SetBkColor(m_clrBackground);
		pDC->SetTextColor(RGB(255, 255, 255)); // 白色
		return (HBRUSH)GetStockObject(NULL_BRUSH);
	}
	else if (nCtlColor == CTLCOLOR_EDIT)
	{
		if (pWnd == &m_editProcessName)
		{
			pDC->SetBkMode(OPAQUE);
			pDC->SetBkColor(RGB(50, 50, 50));
			pDC->SetTextColor(RGB(255, 255, 255));
			static CBrush brush(RGB(50, 50, 50));
			return (HBRUSH)brush.GetSafeHandle();
		}
	}
	else if (nCtlColor == CTLCOLOR_LISTBOX)
	{
		pDC->SetBkMode(OPAQUE);
		pDC->SetBkColor(RGB(45, 45, 45));
		pDC->SetTextColor(RGB(255, 255, 255));
		static CBrush brush(RGB(45, 45, 45));
		return (HBRUSH)brush.GetSafeHandle();
	}

	return hbr;
}

void CMainFrame::AddLog(const CString& text, COLORREF color)
{
	std::lock_guard<std::mutex> lock(m_logMutex);

	CTime time = CTime::GetCurrentTime();
	CString strTime = time.Format(_T("%H:%M:%S"));

	int nIndex = m_listLog.InsertItem(m_listLog.GetItemCount(), strTime);
	m_listLog.SetItemText(nIndex, 1, text);
	m_listLog.SetItemData(nIndex, color);

	// 滚动到底部
	m_listLog.EnsureVisible(nIndex, FALSE);
	
	// 强制刷新
	m_listLog.RedrawItems(nIndex, nIndex);
	m_listLog.Invalidate();
	m_listLog.UpdateWindow();
}

void CMainFrame::StartScanThread()
{
	// 确保之前的线程已结束
	if (m_scanThread.joinable())
	{
		m_scanThread.join();
	}
	
	m_scanThread = std::thread(&CMainFrame::ScanProcess, this);
	m_scanThread.detach();
}

void CMainFrame::ScanProcess()
{
	try
	{
		CString strProcessName;
		m_editProcessName.GetWindowText(strProcessName);

		if (strProcessName.IsEmpty())
		{
			CString* pStr = new CString(_T("错误: 进程名称为空"));
			PostMessage(WM_USER_LOG, 0, (LPARAM)pStr);
			m_bScanning = false;
			PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
			return;
		}

		std::wstring proc = strProcessName.GetString();
		DWORD pid = 0;

		CString* pStr1 = new CString(_T("正在查找进程..."));
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStr1);

		int nRetryCount = 0;
		const int MAX_RETRY = 50; // 最多重试5秒

		do
		{
			if (m_bStopScan)
			{
				CString* pStr2 = new CString(_T("扫描已停止"));
				PostMessage(WM_USER_LOG, 0, (LPARAM)pStr2);
				m_bScanning = false;
				PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
				return;
			}

			pid = utils::find_process_id(proc);
			if (!pid)
			{
				Sleep(100);
				nRetryCount++;
			}
		} while (!pid && !m_bStopScan && nRetryCount < MAX_RETRY);

		if (m_bStopScan)
		{
			m_bScanning = false;
			PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
			return;
		}

		if (!pid)
		{
			CString* pStr = new CString(_T("错误: 未找到进程，请确认进程名称是否正确"));
			PostMessage(WM_USER_LOG, 0, (LPARAM)pStr);
			m_bScanning = false;
			PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
			return;
		}

		CString strMsg;
		strMsg.Format(_T("进程已找到 (PID: %lu)"), pid);
		CString* pStr3 = new CString(strMsg);
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStr3);

		// 检查是否以管理员权限运行
		if (!utils::is_admin())
		{
			CString* pStrAdmin = new CString(_T("警告: 未以管理员权限运行，可能无法打开某些受保护的进程"));
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStrAdmin);
		}

		// 启用调试权限
		CString* pStrDebug = new CString(_T("正在获取调试权限..."));
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStrDebug);
		
		if (utils::enable_debug_privilege())
		{
			CString* pStrDebugOk = new CString(_T("调试权限已启用"));
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStrDebugOk);
		}
		else
		{
			DWORD dwError = GetLastError();
			strMsg.Format(_T("警告: 无法启用调试权限 (错误代码: %lu)，可能无法打开受保护的进程"), dwError);
			CString* pStrDebugFail = new CString(strMsg);
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStrDebugFail);
		}

		// 尝试打开进程
		CString* pStrOpen = new CString(_T("正在打开进程..."));
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStrOpen);
		
		auto* const h_process = OpenProcess(PROCESS_ALL_ACCESS, false, pid);

		if (!h_process || h_process == INVALID_HANDLE_VALUE)
		{
			DWORD dwError = GetLastError();
			strMsg.Format(_T("错误: 无法打开进程句柄 (错误代码: %lu)"), dwError);
			CString* pStr4 = new CString(strMsg);
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStr4);
			m_bScanning = false;
			PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
			return;
		}

		SetHandleInformation(h_process, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_PROTECT_FROM_CLOSE);

		CString* pStr5 = new CString(_T("正在加载模块..."));
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStr5);
		auto* modules = tools::load_modules(h_process);

		if (!modules)
		{
			CString* pStr6 = new CString(_T("错误: 模块加载失败"));
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStr6);
			SetHandleInformation(h_process, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_INHERIT);
			CloseHandle(h_process);
			m_bScanning = false;
			PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
			return;
		}

		auto allMods = modules->all_modules();
		int nTotal = (int)allMods.size();

		if (nTotal == 0)
		{
			CString* pStr = new CString(_T("警告: 未找到任何模块"));
			PostMessage(WM_USER_LOG, 0, (LPARAM)pStr);
			modules->clean();
			SetHandleInformation(h_process, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_INHERIT);
			CloseHandle(h_process);
			m_bScanning = false;
			PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
			return;
		}

		strMsg.Format(_T("模块加载完成，共 %d 个模块"), nTotal);
		CString* pStr7 = new CString(strMsg);
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStr7);

		int nCurrent = 0;
		int nScannedModules = 0;

		CString* pStr8 = new CString(_T("开始扫描模块..."));
		SendMessage(WM_USER_PROGRESS, 0, (LPARAM)pStr8);

		for (auto* mod : allMods)
		{
			if (m_bStopScan)
				break;

			auto* runtime_mod = new runtime::rt_module(h_process, mod);

			if (!runtime_mod->valid_pe())
			{
				delete runtime_mod;
				nCurrent++;
				if (nTotal > 0)
				{
					int nPercent = (nCurrent * 100) / nTotal;
					SendMessage(WM_USER_PROGRESS_POS, nPercent, 0);
				}
				continue;
			}

			nScannedModules++;

			CString strModMsg;
			strModMsg.Format(_T("扫描模块 [%d/%d]: %s"), nCurrent + 1, nTotal, mod->bin_name().c_str());
			CString* pStr9 = new CString(strModMsg);
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStr9);

			try
			{
				CString* pStr10 = new CString(_T("  - 开始导入扫描..."));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr10);
				runtime_mod->check_import(modules);
				CString* pStr10Done = new CString(_T("  - 导入扫描完成"));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr10Done);

				CString* pStr11 = new CString(_T("  - 开始导出扫描..."));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr11);
				runtime_mod->check_export();
				CString* pStr11Done = new CString(_T("  - 导出扫描完成"));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr11Done);

				CString* pStr12 = new CString(_T("  - 开始代码段扫描..."));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr12);
				runtime_mod->check_code_section();
				CString* pStr12Done = new CString(_T("  - 代码段扫描完成"));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr12Done);
			}
			catch (...)
			{
				CString* pStr = new CString(_T("  - 警告: 扫描过程中发生异常"));
				SendMessage(WM_USER_LOG, 0, (LPARAM)pStr);
			}

			nCurrent++;
			if (nTotal > 0)
			{
				int nPercent = (nCurrent * 100) / nTotal;
				// 使用SendMessage确保实时更新进度
				SendMessage(WM_USER_PROGRESS_POS, nPercent, 0);
				
				// 每10%或每5个模块更新一次日志
				if (nCurrent == 1 || nPercent % 10 == 0 || nCurrent % 5 == 0)
				{
					CString strProgress;
					strProgress.Format(_T("扫描进度: %d%% (%d/%d)"), nPercent, nCurrent, nTotal);
					CString* pStr = new CString(strProgress);
					SendMessage(WM_USER_LOG, 0, (LPARAM)pStr);
				}
			}

			delete runtime_mod;
		}

		modules->clean();

		int nHookCount = m_listResults.GetItemCount();
		strMsg.Format(_T("扫描完成！共扫描 %d 个有效模块，发现 %d 个Hook"), nScannedModules, nHookCount);
		CString* pStr13 = new CString(strMsg);
		SendMessage(WM_USER_LOG, 0, (LPARAM)pStr13);
		
		if (nHookCount > 0)
		{
			CString* pStr14 = new CString(_T("警告: 检测到Hook，请查看右侧结果列表"), RGB(255, 200, 0));
			SendMessage(WM_USER_LOG, 0, (LPARAM)pStr14);
		}

		SetHandleInformation(h_process, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_INHERIT);
		CloseHandle(h_process);

		m_bScanning = false;
		PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
	}
	catch (const std::exception& e)
	{
		CString strError;
		strError.Format(_T("异常: %hs"), e.what());
		CString* pStr = new CString(strError);
		PostMessage(WM_USER_LOG, 0, (LPARAM)pStr);
		m_bScanning = false;
		PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
	}
	catch (...)
	{
		CString* pStr = new CString(_T("未知异常: 扫描过程中发生错误"));
		PostMessage(WM_USER_LOG, 0, (LPARAM)pStr);
		m_bScanning = false;
		PostMessage(WM_USER_SCAN_COMPLETE, 0, 0);
	}
}

void CMainFrame::StopScan()
{
	if (!m_bScanning)
		return;

	m_bStopScan = true;
	
	CString* pStr = new CString(_T("正在停止扫描..."));
	PostMessage(WM_USER_LOG, 0, (LPARAM)pStr);

	// 注意：由于线程是detached的，我们不能join它
	// 线程会在完成当前操作后检查m_bStopScan标志并退出
	
	// 等待一小段时间让线程有机会响应停止信号
	Sleep(100);
}

LRESULT CMainFrame::OnLogMessage(WPARAM wParam, LPARAM lParam)
{
	CString* pStr = (CString*)lParam;
	if (pStr)
	{
		AddLog(*pStr);
		delete pStr;
	}
	return 0;
}

LRESULT CMainFrame::OnProgressMessage(WPARAM wParam, LPARAM lParam)
{
	CString* pStr = (CString*)lParam;
	if (pStr)
	{
		AddLog(*pStr, m_clrAccent);
		delete pStr;
	}
	return 0;
}

LRESULT CMainFrame::OnProgressPosMessage(WPARAM wParam, LPARAM lParam)
{
	int nPos = (int)wParam;
	if (nPos >= 0 && nPos <= 100)
	{
		// 确保进度条可见
		if (!m_progressScan.IsWindowVisible())
		{
			m_progressScan.ShowWindow(SW_SHOW);
		}
		
		m_progressScan.SetPos(nPos);
		m_progressScan.BringWindowToTop();
		m_progressScan.RedrawWindow();
		m_progressScan.Invalidate();
		m_progressScan.UpdateWindow();
	}
	return 0;
}

LRESULT CMainFrame::OnScanCompleteMessage(WPARAM wParam, LPARAM lParam)
{
	// 恢复UI状态
	m_bScanning = false;
	m_btnStartScan.ShowWindow(SW_SHOW);
	m_btnStartScan.EnableWindow(TRUE);
	m_btnStopScan.ShowWindow(SW_HIDE);
	m_btnStopScan.EnableWindow(FALSE);
	m_editProcessName.EnableWindow(TRUE);
	
	// 完成时显示100%然后隐藏
	m_progressScan.SetPos(100);
	m_progressScan.Invalidate();
	m_progressScan.UpdateWindow();
	Sleep(500); // 短暂显示100%
	m_progressScan.ShowWindow(SW_HIDE);
	
	return 0;
}

LRESULT CMainFrame::OnHookResultMessage(WPARAM wParam, LPARAM lParam)
{
	struct HookResultData
	{
		CString type;
		CString module;
		CString function;
		CString patchAddr;
		CString originalAddr;
	};

	HookResultData* pData = (HookResultData*)lParam;
	if (pData)
	{
		AddHookResult(pData->type, pData->module, pData->function, pData->patchAddr, pData->originalAddr);
		delete pData;
	}
	return 0;
}

void CMainFrame::AddHookResult(const CString& type, const CString& module, const CString& function, const CString& patchAddr, const CString& originalAddr)
{
	std::lock_guard<std::mutex> lock(m_logMutex);

	int nIndex = m_listResults.InsertItem(m_listResults.GetItemCount(), type);
	m_listResults.SetItemText(nIndex, 1, module);
	m_listResults.SetItemText(nIndex, 2, function);
	m_listResults.SetItemText(nIndex, 3, patchAddr);
	m_listResults.SetItemText(nIndex, 4, originalAddr);
	
	// 设置颜色 - Hook结果用红色显示
	m_listResults.SetItemData(nIndex, RGB(255, 100, 100));

	// 滚动到底部
	m_listResults.EnsureVisible(nIndex, FALSE);
	m_listResults.Invalidate();
}

