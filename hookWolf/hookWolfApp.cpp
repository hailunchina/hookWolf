#include "pch.h"
#include "framework.h"
#include "hookWolfApp.h"
#include "MainFrm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

ChookWolfApp theApp;

ChookWolfApp::ChookWolfApp()
{
}

BOOL ChookWolfApp::InitInstance()
{
	CWinApp::InitInstance();

	CMainFrame* pFrame = new CMainFrame;
	if (!pFrame)
		return FALSE;

	m_pMainWnd = pFrame;

	// 创建窗口 - CFrameWnd::Create的第一个参数是窗口类名，可以为nullptr使用默认
	if (!pFrame->Create(nullptr, _T("hookWolf v1.0")))
	{
		delete pFrame;
		return FALSE;
	}

	pFrame->ShowWindow(SW_SHOW);
	pFrame->UpdateWindow();

	return TRUE;
}

BEGIN_MESSAGE_MAP(ChookWolfApp, CWinApp)
END_MESSAGE_MAP()

