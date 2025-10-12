#pragma once
#include "../shared.h"
#include <commctrl.h>
#include <vector>
#include <string>

#pragma comment(lib, "comctl32.lib")

// 窗口和控件ID定义
#define IDC_PROCESS_LIST        1001
#define IDC_HOOK_RESULT_LIST    1002
#define IDC_STATUS_BAR          1003
#define IDM_SCAN_PROCESS        2001
#define IDM_REFRESH_PROCESS     2002
#define IDM_VIEW_DISASM         2003
#define IDM_COPY_INFO           2004

// Hook检测结果结构
struct HookResult
{
    std::wstring module_name;
    std::wstring hook_type;      // IAT, EAT, Inline
    std::wstring function_name;
    std::wstring original_addr;
    std::wstring hooked_addr;
    std::wstring description;
    DWORD process_id;
    void* address;               // 用于反汇编
};

// 进程信息结构
struct ProcessInfo
{
    DWORD process_id;
    std::wstring process_name;
    std::wstring process_path;
    HICON icon;
};

class MainWindow
{
public:
    MainWindow();
    ~MainWindow();

    // 窗口创建和初始化
    bool Initialize(HINSTANCE hInstance);
    void Show(int nCmdShow);
    int MessageLoop();

    // 窗口过程
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

private:
    // 窗口句柄
    HWND m_hWnd;
    HWND m_hProcessList;
    HWND m_hHookResultList;
    HWND m_hStatusBar;
    HINSTANCE m_hInstance;

    // 右键菜单
    HMENU m_hProcessMenu;
    HMENU m_hResultMenu;

    // 数据存储
    std::vector<ProcessInfo> m_processes;
    std::vector<HookResult> m_hookResults;

    // 当前选中的进程
    DWORD m_selectedProcessId;

    // 私有方法
    void CreateControls();
    void SetupListViews();
    void CreateMenus();
    void ResizeControls();
    
    // 进程相关
    void RefreshProcessList();
    void OnProcessSelected();
    void OnScanProcess();
    
    // Hook结果相关
    void AddHookResult(const HookResult& result);
    void ClearHookResults();
    void OnViewDisassembly();
    void OnCopyInfo();
    
    // 消息处理
    void OnCreate();
    void OnSize(WPARAM wParam, LPARAM lParam);
    void OnNotify(LPARAM lParam);
    void OnContextMenu(HWND hwnd, int x, int y);
    void OnCommand(WPARAM wParam);
    void OnDestroy();

    // 工具方法
    void SetStatusText(const std::wstring& text);
    std::wstring GetSelectedProcessName();
    int GetSelectedHookResult();
    HICON GetProcessIcon(DWORD processId);
    
    // 列表视图辅助方法
    void InsertProcessItem(int index, const ProcessInfo& info);
    void InsertHookResultItem(int index, const HookResult& result);
    void SetListViewColumns();
};

// 全局变量
extern MainWindow* g_pMainWindow;

// 辅助函数
std::wstring FormatAddress(void* addr);
std::wstring GetHookTypeString(int type);
std::wstring GetProcessPath(DWORD processId);
