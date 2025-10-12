#include "../shared.h"
#include "main_window.h"

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // 设置控制台标题（如果需要调试输出）
    SetConsoleTitle(L"HookWolf GUI v1.0 - Debug Console");

    // 创建主窗口
    MainWindow mainWindow;
    
    if (!mainWindow.Initialize(hInstance))
    {
        MessageBox(nullptr, L"无法初始化主窗口", L"错误", MB_OK | MB_ICONERROR);
        return -1;
    }

    // 显示窗口
    mainWindow.Show(nCmdShow);

    // 消息循环
    return mainWindow.MessageLoop();
}
