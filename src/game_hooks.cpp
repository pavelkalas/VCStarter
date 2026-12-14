#include "game_hooks.h"
#include "globals.h"
#include "config.h"
#include <string>
#include <cstring>

decltype(&FreeLibrary)    g_origFreeLibrary    = &FreeLibrary;
decltype(&SetWindowLongA) g_origSetWindowLongA = &SetWindowLongA;

void* g_origRegWriteString;
void* g_origRegReadString;
void* g_origRegQuerySize;
void* g_origGetVideoOpt;
void* g_origLogsFuncA;
void* g_origLogsFuncB;
void* g_origCreateDirForFile;

DWORD g_radioImport;
DWORD g_radioReturn;
DWORD g_radioJumpTarget;

volatile bool g_screenshotPending;


static std::wstring Widen(const std::string& s) { return std::wstring(s.begin(), s.end()); }










__declspec(naked) void RadioCallStub()
{
    __asm
    {
        pop     dword ptr [g_radioJumpTarget]
        push    dword ptr [g_radioReturn]
        mov     dword ptr [g_radioJumpTarget], ecx
        jmp     dword ptr [g_radioImport]
    }
}








char __cdecl Hook_RegWriteString(HKEY key, const char* name, const wchar_t* value)
{
    if (!name)
        return 5;

    static const wchar_t empty[2] = { 0, 0 };
    const wchar_t* data = value ? value : empty;

    std::wstring wname = Widen(name);
    DWORD len = (DWORD)wcslen(data);
    LSTATUS st = RegSetValueExW(key, wname.c_str(), 0, REG_EXPAND_SZ,
                                (const BYTE*)data, len * 2 + 2);
    return st != ERROR_SUCCESS ? -1 : 0;
}


char __cdecl Hook_RegReadString(HKEY key, const char* name, BYTE* data, DWORD size)
{
    std::string sname(name);
    DWORD type;
    LSTATUS st;

    if (sname.compare("Name") != 0 && sname.compare("Filter GameMode") != 0)
    {
        st = RegQueryValueExA(key, name, NULL, &type, data, &size);
    }
    else
    {
        std::wstring wname = Widen(sname);
        st = RegQueryValueExW(key, wname.c_str(), NULL, &type, data, &size);
        if (sname.compare("Name") == 0)
            *(WORD*)(const_cast<char*>(name) + 0x28) = 0;

    }
    return st != ERROR_SUCCESS ? -1 : 0;
}


BYTE __cdecl Hook_RegQuerySize(HKEY key, const char* name, DWORD* pSize)
{
    std::string sname(name);
    DWORD type, size = 0;
    LSTATUS st;

    if (sname.compare("Filter GameMode") == 0)
        st = RegQueryValueExW(key, L"Filter GameMode", NULL, &type, NULL, &size);
    else
        st = RegQueryValueExA(key, name, NULL, &type, NULL, &size);

    if (st != ERROR_SUCCESS)
        return 0xFF;
    *pSize = size;
    return 0;
}




static WNDPROC g_gameWndProc;


static LRESULT CALLBACK VCStarterWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_CHAR)
    {
        switch (wParam)
        {
        case '^':  return 0;

        case 0xC2: wParam = 'A'; break;
        case 0xCA: wParam = 'E'; break;
        case 0xCE: wParam = 'I'; break;
        case 0xD4: wParam = 'O'; break;
        case 0xDB: wParam = 'U'; break;
        case 0xE2: wParam = 'a'; break;
        case 0xEA: wParam = 'e'; break;
        case 0xEE: wParam = 'i'; break;
        case 0xF4: wParam = 'o'; break;
        case 0xFB: wParam = 'u'; break;
        }
    }
    if (!IsWindow(hWnd))
        return 0;
    return CallWindowProcA(g_gameWndProc, hWnd, msg, wParam, lParam);
}


LONG WINAPI Hook_SetWindowLongA(HWND hWnd, int nIndex, LONG dwNewLong)
{
    if (nIndex != GWL_WNDPROC)
        return g_origSetWindowLongA(hWnd, nIndex, dwNewLong);

    if (g_gameWndProc)
        g_origSetWindowLongA(hWnd, GWL_WNDPROC, (LONG)g_gameWndProc);
    LONG prev = g_origSetWindowLongA(hWnd, GWL_WNDPROC, dwNewLong);
    g_gameWndProc = (WNDPROC)g_origSetWindowLongA(hWnd, GWL_WNDPROC, (LONG)VCStarterWndProc);
    return prev;
}






void* __cdecl Hook_GetVideoOpt()
{
    BYTE* opt = (BYTE*)((void* (__cdecl*)())g_origGetVideoOpt)();
    *(DWORD*)(opt + 4) = 0;
    return opt;
}


int __cdecl Hook_LogsFuncA(void* a, void* b, void* c)
{
    if (!c) return 0;
    return ((int (__cdecl*)(void*, void*, void*))g_origLogsFuncA)(a, b, c);
}
int __cdecl Hook_LogsFuncB(void* a, void* b, void* c)
{
    if (!c) return 0;
    return ((int (__cdecl*)(void*, void*, void*))g_origLogsFuncB)(a, b, c);
}



void __cdecl Hook_CreateDirForFile(char* path)
{
    if (path && std::string(path).find("screens\\") != std::string::npos)
        g_screenshotPending = true;
    ((void (__cdecl*)(char*))g_origCreateDirForFile)(path);
}
