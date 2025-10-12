#include "hook_scanner.h"
#include <sstream>
#include <iomanip>

// 反汇编视图对话框资源ID
#define IDD_DISASM_DIALOG   3001
#define IDC_DISASM_LIST     3002
#define IDC_DISASM_ADDRESS  3003
#define IDC_DISASM_FUNCTION 3004

void DisassemblerView::ShowDisassembly(HWND parent, DWORD processId, void* address, 
                                      const std::wstring& functionName)
{
    DisasmData* data = new DisasmData;
    data->processId = processId;
    data->address = address;
    data->functionName = functionName;
    
    // 读取目标地址的代码
    if (!ReadProcessMemory(processId, address, data->codeBytes, 256))
    {
        MessageBox(parent, L"无法读取目标进程内存", L"错误", MB_OK | MB_ICONERROR);
        delete data;
        return;
    }

    // 创建模态对话框
    DialogBoxParam(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDD_DISASM_DIALOG), 
                   parent, DisasmDialogProc, (LPARAM)data);
}

INT_PTR CALLBACK DisassemblerView::DisasmDialogProc(HWND hDlg, UINT message, 
                                                   WPARAM wParam, LPARAM lParam)
{
    static DisasmData* s_data = nullptr;

    switch (message)
    {
    case WM_INITDIALOG:
        {
            s_data = (DisasmData*)lParam;
            
            // 设置窗口标题
            std::wstring title = L"反汇编视图 - " + s_data->functionName;
            SetWindowText(hDlg, title.c_str());
            
            // 设置地址显示
            std::wstring addrText = FormatAddress(s_data->address);
            SetDlgItemText(hDlg, IDC_DISASM_ADDRESS, addrText.c_str());
            
            // 设置函数名显示
            SetDlgItemText(hDlg, IDC_DISASM_FUNCTION, s_data->functionName.c_str());
            
            // 初始化反汇编列表
            HWND hList = GetDlgItem(hDlg, IDC_DISASM_LIST);
            
            // 设置列表视图样式
            ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
            
            // 添加列
            LVCOLUMN lvc = {};
            lvc.mask = LVCF_TEXT | LVCF_WIDTH;
            
            lvc.pszText = (LPWSTR)L"地址";
            lvc.cx = 100;
            ListView_InsertColumn(hList, 0, &lvc);
            
            lvc.pszText = (LPWSTR)L"机器码";
            lvc.cx = 150;
            ListView_InsertColumn(hList, 1, &lvc);
            
            lvc.pszText = (LPWSTR)L"汇编指令";
            lvc.cx = 200;
            ListView_InsertColumn(hList, 2, &lvc);
            
            // 反汇编代码并填充列表
            std::wstring disasmText = DisassembleBytes(s_data->codeBytes, s_data->address);
            
            // 简单的反汇编显示（这里可以集成更专业的反汇编引擎）
            std::wistringstream iss(disasmText);
            std::wstring line;
            int index = 0;
            
            while (std::getline(iss, line) && index < 50) // 最多显示50行
            {
                LVITEM lvi = {};
                lvi.mask = LVIF_TEXT;
                lvi.iItem = index;
                lvi.iSubItem = 0;
                
                // 地址
                wchar_t addrStr[32];
                swprintf_s(addrStr, L"0x%p", (char*)s_data->address + index);
                lvi.pszText = addrStr;
                ListView_InsertItem(hList, &lvi);
                
                // 机器码 (简化显示)
                if (index < (int)s_data->codeBytes.size())
                {
                    wchar_t bytesStr[32];
                    swprintf_s(bytesStr, L"%02X %02X %02X %02X", 
                              s_data->codeBytes[index], 
                              index + 1 < (int)s_data->codeBytes.size() ? s_data->codeBytes[index + 1] : 0,
                              index + 2 < (int)s_data->codeBytes.size() ? s_data->codeBytes[index + 2] : 0,
                              index + 3 < (int)s_data->codeBytes.size() ? s_data->codeBytes[index + 3] : 0);
                    ListView_SetItemText(hList, index, 1, bytesStr);
                }
                
                // 汇编指令 (简化显示)
                ListView_SetItemText(hList, index, 2, (LPWSTR)line.c_str());
                
                index++;
            }
            
            return TRUE;
        }

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            delete s_data;
            EndDialog(hDlg, LOWORD(wParam));
            return TRUE;
        }
        break;
    }
    
    return FALSE;
}

std::wstring DisassemblerView::DisassembleBytes(const std::vector<uint8_t>& bytes, void* baseAddress)
{
    // 简化的反汇编实现
    // 在实际项目中，这里应该集成专业的反汇编引擎如Capstone、Zydis等
    
    std::wostringstream oss;
    
    for (size_t i = 0; i < bytes.size() && i < 100; i += 4) // 简单按4字节分组
    {
        // 这里只是示例，实际需要真正的x86/x64反汇编
        if (i + 3 < bytes.size())
        {
            uint32_t instruction = *reinterpret_cast<const uint32_t*>(&bytes[i]);
            
            // 简单的指令识别（仅作演示）
            if (bytes[i] == 0xE8) // CALL指令
            {
                oss << L"CALL 0x" << std::hex << instruction << std::endl;
            }
            else if (bytes[i] == 0xE9) // JMP指令
            {
                oss << L"JMP 0x" << std::hex << instruction << std::endl;
            }
            else if (bytes[i] == 0x90) // NOP指令
            {
                oss << L"NOP" << std::endl;
            }
            else if (bytes[i] == 0xCC) // INT3指令
            {
                oss << L"INT3" << std::endl;
            }
            else
            {
                oss << L"DB 0x" << std::hex << std::setfill(L'0') << std::setw(2) 
                    << (int)bytes[i] << std::endl;
            }
        }
    }
    
    return oss.str();
}

bool DisassemblerView::ReadProcessMemory(DWORD processId, void* address, 
                                        std::vector<uint8_t>& buffer, size_t size)
{
    HANDLE hProcess = OpenProcess(PROCESS_VM_READ, FALSE, processId);
    if (!hProcess)
        return false;

    buffer.resize(size);
    SIZE_T bytesRead = 0;
    
    BOOL result = ::ReadProcessMemory(hProcess, address, buffer.data(), size, &bytesRead);
    
    CloseHandle(hProcess);
    
    if (result && bytesRead > 0)
    {
        buffer.resize(bytesRead);
        return true;
    }
    
    return false;
}
