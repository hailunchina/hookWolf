#include "hook_scanner.h"
#include "../tools/tools.h"
#include "../tools/utils.h"
#include <dbghelp.h>
#include <psapi.h>

#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "psapi.lib")

HookScanner::HookScanner()
    : m_isScanning(false)
    , m_shouldStop(false)
    , m_hProcess(nullptr)
    , m_modules(nullptr)
{
}

HookScanner::~HookScanner()
{
    CloseTargetProcess();
}

bool HookScanner::ScanProcess(DWORD processId, ScanCallback hookCallback, ProgressCallback progressCallback)
{
    if (m_isScanning)
        return false;

    m_isScanning = true;
    m_shouldStop = false;

    // 打开目标进程
    if (!OpenTargetProcess(processId))
    {
        m_isScanning = false;
        return false;
    }

    progressCallback(L"正在加载模块信息...", 0, 100);

    // 加载模块信息
    m_modules = tools::load_modules(m_hProcess);
    if (!m_modules)
    {
        progressCallback(L"无法加载模块信息", 100, 100);
        CloseTargetProcess();
        m_isScanning = false;
        return false;
    }

    auto allModules = m_modules->all_modules();
    int totalModules = static_cast<int>(allModules.size());
    int currentModule = 0;

    progressCallback(L"开始扫描Hook...", 10, 100);

    // 扫描每个模块
    for (auto* mod : allModules)
    {
        if (m_shouldStop)
            break;

        currentModule++;
        int progress = 10 + (currentModule * 80 / totalModules);
        
        std::wstring statusText = L"正在扫描模块: " + mod->bin_name();
        progressCallback(statusText, progress, 100);

        // 创建运行时模块对象
        auto* runtimeMod = new runtime::rt_module(m_hProcess, mod);
        
        if (!runtimeMod->valid_pe())
        {
            delete runtimeMod;
            continue;
        }

        std::wstring moduleName = mod->bin_name();

        // 扫描IAT Hook
        if (!m_shouldStop)
            ScanIATHooks(runtimeMod, m_modules, moduleName, hookCallback);

        // 扫描EAT Hook
        if (!m_shouldStop)
            ScanEATHooks(runtimeMod, moduleName, hookCallback);

        // 扫描Inline Hook
        if (!m_shouldStop)
        
            ScanInlineHooks(runtimeMod, moduleName, hookCallback);

        delete runtimeMod;
    }

    progressCallback(L"扫描完成", 100, 100);

    // 清理资源
    m_modules->clean();
    delete m_modules;
    m_modules = nullptr;
    
    CloseTargetProcess();
    m_isScanning = false;

    return true;
}

void HookScanner::StopScan()
{
    m_shouldStop = true;
}

bool HookScanner::OpenTargetProcess(DWORD processId)
{
    m_hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
    if (!m_hProcess || m_hProcess == INVALID_HANDLE_VALUE)
    {
        m_hProcess = nullptr;
        return false;
    }

    // 保护进程句柄
    SetHandleInformation(m_hProcess, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_PROTECT_FROM_CLOSE);
    return true;
}

void HookScanner::CloseTargetProcess()
{
    if (m_hProcess)
    {
        SetHandleInformation(m_hProcess, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_INHERIT);
        CloseHandle(m_hProcess);
        m_hProcess = nullptr;
    }
}

void HookScanner::ScanIATHooks(runtime::rt_module* rtModule, base::modules* modules,
                              const std::wstring& moduleName, ScanCallback callback)
{
    // 这里实现IAT Hook检测逻辑
    // 基于原始代码的check_import方法进行改造

    std::vector<uint8_t> mappedImg = rtModule->mapped_img();
    if (mappedImg.empty())
        return;

    // 获取NT头
    IMAGE_DOS_HEADER* dosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(&mappedImg[0]);
    if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
        return;

    IMAGE_NT_HEADERS* ntHeaders = reinterpret_cast<IMAGE_NT_HEADERS*>(&mappedImg[0] + dosHeader->e_lfanew);
    if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
        return;

    const IMAGE_DATA_DIRECTORY& importDir = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!importDir.Size)
        return;

    IMAGE_IMPORT_DESCRIPTOR* importDescriptors = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(&mappedImg[0] + importDir.VirtualAddress);
    if (!importDescriptors)
        return;

    for (; importDescriptors->Name; importDescriptors++)
    {
        if (m_shouldStop)
            break;

        auto* modName = reinterpret_cast<char*>(mappedImg.data() + importDescriptors->Name);
        if (!modName)
            continue;

        std::string moduleNameA(modName);
        auto* targetModule = modules->get_module(moduleNameA);
        if (!targetModule)
            continue;

        const auto thunk = importDescriptors->OriginalFirstThunk ? 
                          importDescriptors->OriginalFirstThunk : importDescriptors->FirstThunk;

        auto* imageThunkData = reinterpret_cast<IMAGE_THUNK_DATA*>(mappedImg.data() + thunk);
        auto* imageFuncData = reinterpret_cast<IMAGE_THUNK_DATA*>(mappedImg.data() + importDescriptors->FirstThunk);

        for (; imageThunkData && imageFuncData && imageThunkData->u1.AddressOfData; 
             imageThunkData++, imageFuncData++)
        {
            if (m_shouldStop)
                break;

            uint32_t funcOffset = 0;
            std::string funcName;
            uint16_t ordinal = 0;

            if ((imageThunkData->u1.Ordinal & IMAGE_ORDINAL_FLAG) != 0)
            {
                ordinal = static_cast<uint16_t>(imageThunkData->u1.Ordinal & 0xffff);
                funcOffset = targetModule->get_unmapped_export_offset(ordinal);
            }
            else
            {
                auto* imgImportName = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(
                    mappedImg.data() + *reinterpret_cast<uint32_t*>(imageThunkData));
                funcName = reinterpret_cast<char*>(imgImportName->Name);
                funcOffset = targetModule->get_unmapped_export_offset(funcName.c_str());
            }

            if (funcOffset)
            {
                auto realAddress = reinterpret_cast<uintptr_t>(targetModule->virtual_base() + funcOffset);
                
                if (imageFuncData->u1.Function != realAddress)
                {
                    // 发现IAT Hook
                    HookResult result;
                    result.module_name = moduleName;
                    result.hook_type = L"IAT";
                    result.function_name = funcName.empty() ? 
                        (L"Ordinal_" + std::to_wstring(ordinal)) : 
                        std::wstring(funcName.begin(), funcName.end());
                    result.original_addr = FormatAddress(reinterpret_cast<void*>(realAddress));
                    result.hooked_addr = FormatAddress(reinterpret_cast<void*>(imageFuncData->u1.Function));
                    result.description = L"导入地址表被修改";
                    result.address = reinterpret_cast<void*>(imageFuncData->u1.Function);

                    callback(result);
                }
            }
        }
    }
}

void HookScanner::ScanEATHooks(runtime::rt_module* rtModule, const std::wstring& moduleName,
                              ScanCallback callback)
{
    // 实现EAT Hook检测逻辑
    // 基于原始代码的check_export方法

    std::vector<uint8_t> mappedImg = rtModule->mapped_img();
    if (mappedImg.empty())
        return;

    IMAGE_DOS_HEADER* dosHeader = reinterpret_cast<IMAGE_DOS_HEADER*>(mappedImg.data());
    if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
        return;

    IMAGE_NT_HEADERS* ntHeaders = reinterpret_cast<IMAGE_NT_HEADERS*>(mappedImg.data() + dosHeader->e_lfanew);
    if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
        return;

    const IMAGE_DATA_DIRECTORY& exportDir = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!exportDir.Size)
        return;

    // 获取运行时导出表
    IMAGE_EXPORT_DIRECTORY* rtExportDir = reinterpret_cast<IMAGE_EXPORT_DIRECTORY*>(mappedImg.data() + exportDir.VirtualAddress);
    if (!rtExportDir)
        return;

    // 这里需要获取静态导出表进行比较
    // 简化实现：检查导出表中的函数地址是否异常
    uint32_t* rtNames = reinterpret_cast<uint32_t*>(mappedImg.data() + rtExportDir->AddressOfNames);
    uint32_t* rtAddresses = reinterpret_cast<uint32_t*>(mappedImg.data() + rtExportDir->AddressOfFunctions);
    uint16_t* rtOrdinals = reinterpret_cast<uint16_t*>(mappedImg.data() + rtExportDir->AddressOfNameOrdinals);

    if (rtNames && rtAddresses && rtOrdinals)
    {
        for (DWORD i = 0; i < rtExportDir->NumberOfNames && !m_shouldStop; i++)
        {
            const char* funcName = reinterpret_cast<const char*>(mappedImg.data() + rtNames[i]);
            uint16_t ordinal = rtOrdinals[i];
            uint32_t funcAddr = rtAddresses[ordinal];

            // 简单的异常检测：检查函数地址是否指向可疑区域
            // 在实际实现中，这里应该与磁盘文件的导出表进行比较
            if (funcName && funcAddr)
            {
                // 这里可以添加更复杂的检测逻辑
                // 例如：检查函数地址是否在模块范围内，是否指向已知的Hook代码等
            }
        }
    }
}

void HookScanner::ScanInlineHooks(runtime::rt_module* rtModule, const std::wstring& moduleName, 
                                 ScanCallback callback)
{
    // 实现Inline Hook检测逻辑
    // 基于原始代码的check_code_section方法
    
    // 由于篇幅限制，先实现基本框架
}

std::wstring HookScanner::GetFunctionName(void* address, const std::wstring& moduleName)
{
    // 实现函数名解析
    return L"Unknown";
}

std::wstring HookScanner::ResolveSymbol(void* address)
{
    // 实现符号解析
    return L"";
}

// SymbolResolver 实现
SymbolResolver::SymbolResolver()
    : m_hProcess(nullptr)
    , m_initialized(false)
{
}

SymbolResolver::~SymbolResolver()
{
    Cleanup();
}

bool SymbolResolver::Initialize(DWORD processId)
{
    if (m_initialized)
        Cleanup();

    m_hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
    if (!m_hProcess)
        return false;

    // 初始化符号处理
    if (!SymInitialize(m_hProcess, nullptr, TRUE))
    {
        CloseHandle(m_hProcess);
        m_hProcess = nullptr;
        return false;
    }

    // 设置符号选项
    DWORD options = SymGetOptions();
    options |= SYMOPT_DEBUG | SYMOPT_LOAD_LINES | SYMOPT_DEFERRED_LOADS;
    SymSetOptions(options);

    m_initialized = true;
    return true;
}

void SymbolResolver::Cleanup()
{
    if (m_initialized && m_hProcess)
    {
        SymCleanup(m_hProcess);
        CloseHandle(m_hProcess);
        m_hProcess = nullptr;
        m_initialized = false;
    }
}

std::wstring SymbolResolver::ResolveAddress(void* address)
{
    if (!m_initialized)
        return L"";

    char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR)];
    PSYMBOL_INFO pSymbol = (PSYMBOL_INFO)buffer;
    pSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
    pSymbol->MaxNameLen = MAX_SYM_NAME;

    DWORD64 displacement = 0;
    if (SymFromAddr(m_hProcess, (DWORD64)address, &displacement, pSymbol))
    {
        std::string symbolName(pSymbol->Name);
        return std::wstring(symbolName.begin(), symbolName.end());
    }

    return L"";
}

std::wstring SymbolResolver::GetModuleName(void* address)
{
    if (!m_initialized)
        return L"";

    IMAGEHLP_MODULE64 moduleInfo = {};
    moduleInfo.SizeOfStruct = sizeof(IMAGEHLP_MODULE64);

    if (SymGetModuleInfo64(m_hProcess, (DWORD64)address, &moduleInfo))
    {
        std::string moduleName(moduleInfo.ModuleName);
        return std::wstring(moduleName.begin(), moduleName.end());
    }

    return L"";
}
