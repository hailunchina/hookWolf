#include "pch.h"
#include "framework.h"
#include "HookCapture.h"
#include "MainFrm.h"
#include "resource.h"
#include <sstream>
#include <iomanip>
#include <stdio.h>

CMainFrame* CHookCapture::s_pMainFrame = nullptr;
std::stringstream CHookCapture::s_buffer;

void CHookCapture::SetMainFrame(CMainFrame* pFrame)
{
	s_pMainFrame = pFrame;
}

void CHookCapture::CaptureHook(const char* type, const char* module, const char* function, uintptr_t patchAddr, uintptr_t originalAddr)
{
	if (!s_pMainFrame)
		return;

	struct HookResultData
	{
		CString type;
		CString module;
		CString function;
		CString patchAddr;
		CString originalAddr;
	};

	HookResultData* pData = new HookResultData;
	pData->type = CString(type);
	pData->module = CString(module);
	
	if (function && strlen(function) > 0)
		pData->function = CString(function);
	else
		pData->function = _T("(Ordinal)");

	char szPatch[64] = {0};
	char szOriginal[64] = {0};
	sprintf_s(szPatch, "0x%016llX", (unsigned long long)patchAddr);
	sprintf_s(szOriginal, "0x%016llX", (unsigned long long)originalAddr);
	
	pData->patchAddr = CString(szPatch);
	pData->originalAddr = CString(szOriginal);

	s_pMainFrame->PostMessage(WM_USER_HOOK_RESULT, 0, (LPARAM)pData);
}

