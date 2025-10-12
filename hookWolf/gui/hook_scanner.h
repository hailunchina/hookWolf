#pragma once
#include "../shared.h"
#include "../base_modules/base_modules.h"
#include "../base_modules/rt_module.h"
#include "main_window.h"
#include <functional>

// Hook扫描器类
class HookScanner
{
public:
    // 扫描回调函数类型
    using ScanCallback = std::function<void(const HookResult&)>;
    using ProgressCallback = std::function<void(const std::wstring&, int, int)>;

    HookScanner();
    ~HookScanner();

    // 扫描指定进程的Hook
    bool ScanProcess(DWORD processId, ScanCallback hookCallback, ProgressCallback progressCallback);

    // 停止扫描
    void StopScan();

    // 获取扫描状态
    bool IsScanning() const { return m_isScanning; }

private:
    bool m_isScanning;
    bool m_shouldStop;
    HANDLE m_hProcess;
    base::modules* m_modules;

    // 扫描不同类型的Hook
    void ScanIATHooks(runtime::rt_module* rtModule, base::modules* modules, 
                     const std::wstring& moduleName, ScanCallback callback);
    void ScanEATHooks(runtime::rt_module* rtModule, const std::wstring& moduleName, 
                     ScanCallback callback);
    void ScanInlineHooks(runtime::rt_module* rtModule, const std::wstring& moduleName, 
                        ScanCallback callback);

    // 辅助方法
    std::wstring GetFunctionName(void* address, const std::wstring& moduleName);
    std::wstring ResolveSymbol(void* address);
    bool OpenTargetProcess(DWORD processId);
    void CloseTargetProcess();
};

// 符号解析器类
class SymbolResolver
{
public:
    SymbolResolver();
    ~SymbolResolver();

    // 初始化符号解析
    bool Initialize(DWORD processId);
    void Cleanup();

    // 解析地址到符号名
    std::wstring ResolveAddress(void* address);
    std::wstring GetModuleName(void* address);

private:
    HANDLE m_hProcess;
    bool m_initialized;
    
    // 符号相关
    bool LoadSymbols();
    void UnloadSymbols();
};

// 反汇编器类 (简单实现)
class DisassemblerView
{
public:
    static void ShowDisassembly(HWND parent, DWORD processId, void* address, 
                               const std::wstring& functionName);

private:
    static INT_PTR CALLBACK DisasmDialogProc(HWND hDlg, UINT message, 
                                            WPARAM wParam, LPARAM lParam);
    
    struct DisasmData
    {
        DWORD processId;
        void* address;
        std::wstring functionName;
        std::vector<uint8_t> codeBytes;
    };
    
    static std::wstring DisassembleBytes(const std::vector<uint8_t>& bytes, void* baseAddress);
    static bool ReadProcessMemory(DWORD processId, void* address, std::vector<uint8_t>& buffer, size_t size);
};
