#include "main_window.h"
#include "hook_scanner.h"
#include "../base_modules/base_modules.h"
#include "../tools/tools.h"
#include "../tools/utils.h"
#include "../base_modules/rt_module.h"
#include <shellapi.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <windowsx.h>  // 添加这个头文件以支持GET_X_LPARAM和GET_Y_LPARAM宏

MainWindow* g_pMainWindow = nullptr;

MainWindow::MainWindow()
    : m_hWnd(nullptr)
    , m_hProcessList(nullptr)
    , m_hHookResultList(nullptr)
    , m_hStatusBar(nullptr)
    , m_hInstance(nullptr)
    , m_hProcessMenu(nullptr)
    , m_hResultMenu(nullptr)
    , m_selectedProcessId(0)
{
    g_pMainWindow = this;
}

MainWindow::~MainWindow()
{
    if (m_hProcessMenu)
        DestroyMenu(m_hProcessMenu);
    if (m_hResultMenu)
        DestroyMenu(m_hResultMenu);
    
    g_pMainWindow = nullptr;
}

bool MainWindow::Initialize(HINSTANCE hInstance)
{
    m_hInstance = hInstance;

    // 初始化通用控件
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES;
    InitCommonControlsEx(&icex);

    // 注册窗口类
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"HookWolfMainWindow";
    wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    if (!RegisterClassEx(&wc))
        return false;

    // 创建主窗口
    m_hWnd = CreateWindowEx(
        0,
        L"HookWolfMainWindow",
        L"HookWolf GUI v1.0 - Hook检测工具",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1200, 800,
        nullptr, nullptr, hInstance, this
    );

    return m_hWnd != nullptr;
}

void MainWindow::Show(int nCmdShow)
{
    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);
}

int MainWindow::MessageLoop()
{
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    MainWindow* pThis = nullptr;

    if (uMsg == WM_NCCREATE)
    {
        CREATESTRUCT* pCreate = (CREATESTRUCT*)lParam;
        pThis = (MainWindow*)pCreate->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)pThis);
        pThis->m_hWnd = hwnd;
    }
    else
    {
        pThis = (MainWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (pThis)
    {
        switch (uMsg)
        {
        case WM_CREATE:
            pThis->OnCreate();
            return 0;

        case WM_SIZE:
            pThis->OnSize(wParam, lParam);
            return 0;

        case WM_NOTIFY:
            pThis->OnNotify(lParam);
            return 0;

        case WM_CONTEXTMENU:
            pThis->OnContextMenu((HWND)wParam, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_COMMAND:
            pThis->OnCommand(wParam);
            return 0;

        case WM_DESTROY:
            pThis->OnDestroy();
            return 0;
        }
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void MainWindow::OnCreate()
{
    CreateControls();
    SetupListViews();
    CreateMenus();
    RefreshProcessList();
    SetStatusText(L"就绪 - 请选择进程进行Hook检测");
}

void MainWindow::CreateControls()
{
    // 创建进程列表控件
    m_hProcessList = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEW,
        L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        10, 10, 580, 700,
        m_hWnd, (HMENU)IDC_PROCESS_LIST, m_hInstance, nullptr
    );

    // 创建Hook结果列表控件
    m_hHookResultList = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        WC_LISTVIEW,
        L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        600, 10, 580, 700,
        m_hWnd, (HMENU)IDC_HOOK_RESULT_LIST, m_hInstance, nullptr
    );

    // 创建状态栏
    m_hStatusBar = CreateWindowEx(
        0,
        STATUSCLASSNAME,
        L"",
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0,
        m_hWnd, (HMENU)IDC_STATUS_BAR, m_hInstance, nullptr
    );
}

void MainWindow::SetupListViews()
{
    // 设置进程列表列
    LVCOLUMN lvc = {};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    lvc.pszText = (LPWSTR)L"进程ID";
    lvc.cx = 80;
    lvc.iSubItem = 0;
    ListView_InsertColumn(m_hProcessList, 0, &lvc);

    lvc.pszText = (LPWSTR)L"进程名称";
    lvc.cx = 200;
    lvc.iSubItem = 1;
    ListView_InsertColumn(m_hProcessList, 1, &lvc);

    lvc.pszText = (LPWSTR)L"进程路径";
    lvc.cx = 300;
    lvc.iSubItem = 2;
    ListView_InsertColumn(m_hProcessList, 2, &lvc);

    // 设置Hook结果列表列
    lvc.pszText = (LPWSTR)L"模块";
    lvc.cx = 120;
    lvc.iSubItem = 0;
    ListView_InsertColumn(m_hHookResultList, 0, &lvc);

    lvc.pszText = (LPWSTR)L"Hook类型";
    lvc.cx = 80;
    lvc.iSubItem = 1;
    ListView_InsertColumn(m_hHookResultList, 1, &lvc);

    lvc.pszText = (LPWSTR)L"函数名";
    lvc.cx = 150;
    lvc.iSubItem = 2;
    ListView_InsertColumn(m_hHookResultList, 2, &lvc);

    lvc.pszText = (LPWSTR)L"原始地址";
    lvc.cx = 100;
    lvc.iSubItem = 3;
    ListView_InsertColumn(m_hHookResultList, 3, &lvc);

    lvc.pszText = (LPWSTR)L"Hook地址";
    lvc.cx = 100;
    lvc.iSubItem = 4;
    ListView_InsertColumn(m_hHookResultList, 4, &lvc);

    // 设置扩展样式
    ListView_SetExtendedListViewStyle(m_hProcessList, 
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    ListView_SetExtendedListViewStyle(m_hHookResultList, 
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
}

void MainWindow::CreateMenus()
{
    // 创建进程列表右键菜单
    m_hProcessMenu = CreatePopupMenu();
    AppendMenu(m_hProcessMenu, MF_STRING, IDM_SCAN_PROCESS, L"扫描进程Hook(&S)");
    AppendMenu(m_hProcessMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenu(m_hProcessMenu, MF_STRING, IDM_REFRESH_PROCESS, L"刷新进程列表(&R)");

    // 创建Hook结果列表右键菜单
    m_hResultMenu = CreatePopupMenu();
    AppendMenu(m_hResultMenu, MF_STRING, IDM_VIEW_DISASM, L"查看反汇编(&D)");
    AppendMenu(m_hResultMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenu(m_hResultMenu, MF_STRING, IDM_COPY_INFO, L"复制信息(&C)");
}

void MainWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    if (wParam == SIZE_MINIMIZED)
        return;

    ResizeControls();

    // 调整状态栏大小
    SendMessage(m_hStatusBar, WM_SIZE, 0, 0);
}

void MainWindow::ResizeControls()
{
    RECT clientRect;
    GetClientRect(m_hWnd, &clientRect);

    int width = clientRect.right - clientRect.left;
    int height = clientRect.bottom - clientRect.top;

    // 状态栏高度
    RECT statusRect;
    GetWindowRect(m_hStatusBar, &statusRect);
    int statusHeight = statusRect.bottom - statusRect.top;

    // 可用高度
    int availableHeight = height - statusHeight - 20;

    // 左右各占一半，中间留10像素间隔
    int listWidth = (width - 30) / 2;

    // 调整进程列表大小
    SetWindowPos(m_hProcessList, nullptr,
        10, 10, listWidth, availableHeight,
        SWP_NOZORDER);

    // 调整Hook结果列表大小
    SetWindowPos(m_hHookResultList, nullptr,
        20 + listWidth, 10, listWidth, availableHeight,
        SWP_NOZORDER);
}

void MainWindow::RefreshProcessList()
{
    // 清空现有列表
    ListView_DeleteAllItems(m_hProcessList);
    m_processes.clear();

    SetStatusText(L"正在刷新进程列表...");

    // 枚举系统进程
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
    {
        SetStatusText(L"无法枚举系统进程");
        return;
    }

    PROCESSENTRY32W pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32W);

    if (Process32FirstW(hSnapshot, &pe32))
    {
        int index = 0;
        do
        {
            ProcessInfo info;
            info.process_id = pe32.th32ProcessID;
            info.process_name = pe32.szExeFile;
            info.process_path = GetProcessPath(pe32.th32ProcessID);
            info.icon = GetProcessIcon(pe32.th32ProcessID);

            m_processes.push_back(info);
            InsertProcessItem(index++, info);

        } while (Process32NextW(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    SetStatusText(L"进程列表刷新完成");
}

void MainWindow::InsertProcessItem(int index, const ProcessInfo& info)
{
    LVITEM lvi = {};
    lvi.mask = LVIF_TEXT | LVIF_PARAM;
    lvi.iItem = index;
    lvi.iSubItem = 0;
    lvi.lParam = (LPARAM)info.process_id;

    // 进程ID
    wchar_t pidStr[32];
    swprintf_s(pidStr, L"%d", info.process_id);
    lvi.pszText = pidStr;
    ListView_InsertItem(m_hProcessList, &lvi);

    // 进程名称
    ListView_SetItemText(m_hProcessList, index, 1, (LPWSTR)info.process_name.c_str());

    // 进程路径
    ListView_SetItemText(m_hProcessList, index, 2, (LPWSTR)info.process_path.c_str());
}

void MainWindow::SetStatusText(const std::wstring& text)
{
    SendMessage(m_hStatusBar, SB_SETTEXT, 0, (LPARAM)text.c_str());
}

void MainWindow::OnNotify(LPARAM lParam)
{
    LPNMHDR pnmh = (LPNMHDR)lParam;

    if (pnmh->hwndFrom == m_hProcessList)
    {
        if (pnmh->code == LVN_ITEMCHANGED)
        {
            LPNMLISTVIEW pnmlv = (LPNMLISTVIEW)lParam;
            if (pnmlv->uNewState & LVIS_SELECTED)
            {
                OnProcessSelected();
            }
        }
    }
    else if (pnmh->hwndFrom == m_hHookResultList)
    {
        if (pnmh->code == NM_DBLCLK)
        {
            OnViewDisassembly();
        }
    }
}

void MainWindow::OnContextMenu(HWND hwnd, int x, int y)
{
    if (hwnd == m_hProcessList)
    {
        int selected = ListView_GetNextItem(m_hProcessList, -1, LVNI_SELECTED);
        if (selected != -1)
        {
            TrackPopupMenu(m_hProcessMenu, TPM_RIGHTBUTTON, x, y, 0, m_hWnd, nullptr);
        }
    }
    else if (hwnd == m_hHookResultList)
    {
        int selected = ListView_GetNextItem(m_hHookResultList, -1, LVNI_SELECTED);
        if (selected != -1)
        {
            TrackPopupMenu(m_hResultMenu, TPM_RIGHTBUTTON, x, y, 0, m_hWnd, nullptr);
        }
    }
}

void MainWindow::OnCommand(WPARAM wParam)
{
    switch (LOWORD(wParam))
    {
    case IDM_SCAN_PROCESS:
        OnScanProcess();
        break;

    case IDM_REFRESH_PROCESS:
        RefreshProcessList();
        break;

    case IDM_VIEW_DISASM:
        OnViewDisassembly();
        break;

    case IDM_COPY_INFO:
        OnCopyInfo();
        break;
    }
}

void MainWindow::OnProcessSelected()
{
    int selected = ListView_GetNextItem(m_hProcessList, -1, LVNI_SELECTED);
    if (selected != -1)
    {
        LVITEM lvi = {};
        lvi.mask = LVIF_PARAM;
        lvi.iItem = selected;
        ListView_GetItem(m_hProcessList, &lvi);

        m_selectedProcessId = (DWORD)lvi.lParam;

        std::wstring statusText = L"已选择进程: " + GetSelectedProcessName() +
                                 L" (PID: " + std::to_wstring(m_selectedProcessId) + L")";
        SetStatusText(statusText);
    }
}

std::wstring MainWindow::GetSelectedProcessName()
{
    for (const auto& proc : m_processes)
    {
        if (proc.process_id == m_selectedProcessId)
        {
            return proc.process_name;
        }
    }
    return L"未知进程";
}

void MainWindow::OnScanProcess()
{
    if (m_selectedProcessId == 0)
    {
        MessageBox(m_hWnd, L"请先选择要扫描的进程", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }

    // 清空之前的结果
    ClearHookResults();

    // 创建Hook扫描器
    HookScanner scanner;

    // 设置回调函数
    auto hookCallback = [this](const HookResult& result) {
        AddHookResult(result);
    };

    auto progressCallback = [this](const std::wstring& status, int current, int total) {
        SetStatusText(status);
        // 这里可以添加进度条更新
    };

    // 开始扫描
    std::wstring processName = GetSelectedProcessName();
    SetStatusText(L"正在扫描进程: " + processName + L"...");

    if (!scanner.ScanProcess(m_selectedProcessId, hookCallback, progressCallback))
    {
        MessageBox(m_hWnd, L"无法扫描指定进程，可能是权限不足或进程已退出",
                  L"扫描失败", MB_OK | MB_ICONERROR);
        SetStatusText(L"扫描失败");
    }
    else
    {
        std::wstring resultText = L"扫描完成 - 发现 " + std::to_wstring(m_hookResults.size()) + L" 个Hook";
        SetStatusText(resultText);
    }
}

void MainWindow::AddHookResult(const HookResult& result)
{
    m_hookResults.push_back(result);
    int index = static_cast<int>(m_hookResults.size() - 1);
    InsertHookResultItem(index, result);
}

void MainWindow::ClearHookResults()
{
    ListView_DeleteAllItems(m_hHookResultList);
    m_hookResults.clear();
}

void MainWindow::InsertHookResultItem(int index, const HookResult& result)
{
    LVITEM lvi = {};
    lvi.mask = LVIF_TEXT | LVIF_PARAM;
    lvi.iItem = index;
    lvi.iSubItem = 0;
    lvi.lParam = (LPARAM)index;

    // 模块名
    lvi.pszText = (LPWSTR)result.module_name.c_str();
    ListView_InsertItem(m_hHookResultList, &lvi);

    // Hook类型
    ListView_SetItemText(m_hHookResultList, index, 1, (LPWSTR)result.hook_type.c_str());

    // 函数名
    ListView_SetItemText(m_hHookResultList, index, 2, (LPWSTR)result.function_name.c_str());

    // 原始地址
    ListView_SetItemText(m_hHookResultList, index, 3, (LPWSTR)result.original_addr.c_str());

    // Hook地址
    ListView_SetItemText(m_hHookResultList, index, 4, (LPWSTR)result.hooked_addr.c_str());
}

void MainWindow::OnViewDisassembly()
{
    int selected = GetSelectedHookResult();
    if (selected == -1)
    {
        MessageBox(m_hWnd, L"请先选择一个Hook结果", L"提示", MB_OK | MB_ICONINFORMATION);
        return;
    }

    const HookResult& result = m_hookResults[selected];

    // 显示反汇编窗口
    DisassemblerView::ShowDisassembly(m_hWnd, m_selectedProcessId, result.address, result.function_name);
}

void MainWindow::OnCopyInfo()
{
    int selected = GetSelectedHookResult();
    if (selected == -1)
        return;

    const HookResult& result = m_hookResults[selected];

    std::wstring info = L"模块: " + result.module_name + L"\r\n" +
                       L"Hook类型: " + result.hook_type + L"\r\n" +
                       L"函数名: " + result.function_name + L"\r\n" +
                       L"原始地址: " + result.original_addr + L"\r\n" +
                       L"Hook地址: " + result.hooked_addr + L"\r\n" +
                       L"描述: " + result.description;

    // 复制到剪贴板
    if (OpenClipboard(m_hWnd))
    {
        EmptyClipboard();

        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, (info.length() + 1) * sizeof(wchar_t));
        if (hMem)
        {
            wchar_t* pMem = (wchar_t*)GlobalLock(hMem);
            wcscpy_s(pMem, info.length() + 1, info.c_str());
            GlobalUnlock(hMem);

            SetClipboardData(CF_UNICODETEXT, hMem);
        }

        CloseClipboard();
        SetStatusText(L"Hook信息已复制到剪贴板");
    }
}

int MainWindow::GetSelectedHookResult()
{
    int selected = ListView_GetNextItem(m_hHookResultList, -1, LVNI_SELECTED);
    if (selected != -1)
    {
        LVITEM lvi = {};
        lvi.mask = LVIF_PARAM;
        lvi.iItem = selected;
        ListView_GetItem(m_hHookResultList, &lvi);
        return (int)lvi.lParam;
    }
    return -1;
}

HICON MainWindow::GetProcessIcon(DWORD processId)
{
    HICON hIcon = nullptr;

    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess)
    {
        wchar_t processPath[MAX_PATH];
        if (GetModuleFileNameEx(hProcess, nullptr, processPath, MAX_PATH))
        {
            SHFILEINFO sfi = {};
            if (SHGetFileInfo(processPath, 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_SMALLICON))
            {
                hIcon = sfi.hIcon;
            }
        }
        CloseHandle(hProcess);
    }

    return hIcon ? hIcon : LoadIcon(nullptr, IDI_APPLICATION);
}

void MainWindow::OnDestroy()
{
    PostQuitMessage(0);
}

// 辅助函数实现
std::wstring FormatAddress(void* addr)
{
    wchar_t buffer[32];
    swprintf_s(buffer, L"0x%p", addr);
    return std::wstring(buffer);
}

std::wstring GetHookTypeString(int type)
{
    switch (type)
    {
    case 0: return L"IAT";
    case 1: return L"EAT";
    case 2: return L"Inline";
    default: return L"Unknown";
    }
}

std::wstring GetProcessPath(DWORD processId)
{
    std::wstring path;

    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processId);
    if (hProcess)
    {
        wchar_t processPath[MAX_PATH];
        if (GetModuleFileNameEx(hProcess, nullptr, processPath, MAX_PATH))
        {
            path = processPath;
        }
        CloseHandle(hProcess);
    }

    return path;
}
