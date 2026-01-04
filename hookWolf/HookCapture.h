#pragma once
#include <string>
#include <sstream>
#include <cstdint>

// 前向声明
class CMainFrame;

class CHookCapture
{
public:
	static CMainFrame* s_pMainFrame;
	static std::stringstream s_buffer;

	static void SetMainFrame(CMainFrame* pFrame);
	static void CaptureHook(const char* type, const char* module, const char* function, uintptr_t patchAddr, uintptr_t originalAddr);
};

