#include <windows.h>
#include <process.h>
#include <imm.h>
#include <dsound.h>
#include <detours.h>
#include <string>

#include "config.h"
#include "memory.h"
#include "globals.h"
#include "game_hooks.h"
#include "d3d8to9.h"

#pragma comment(lib, "imm32.lib")
#pragma comment(lib, "dsound.lib")
#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "detours.lib")

HMODULE g_hSelf;
BYTE*   g_gameDll;
BYTE*   g_logsDll;
BYTE*   g_exeBase;


static const wchar_t* g_versionString = L"> VCStarter v1.7 BETA";





void* g_origDirect3DCreate8;

static const DWORD kGameDllCrc = 0x446AA0D9;
static const DWORD kLogsDllCrc = 0x5DFCBCD0;

static bool g_initialized;


static void InitVCStarter()
{

    bool badVersion = true;
    if (FileCrc32("game.dll") == kGameDllCrc && FileCrc32("logs.dll") == kLogsDllCrc)
        badVersion = false;
    if (badVersion)
    {
        MessageBoxA(NULL,
                    "No valid Vietcong version found!\n"
                    "This program requires Vietcong v1.6 and original game/logs.dll files.",
                    "VCStarter: Error", MB_ICONERROR | MB_TOPMOST);
        TerminateProcess(GetCurrentProcess(), 0);
    }

    LoadConfig();
    ImmDisableIME((DWORD)-1);
    InitializeCriticalSection(&g_linesLock);

    g_gameDll = (BYTE*)GetModuleHandleA("game.dll");
    g_logsDll = (BYTE*)GetModuleHandleA("logs.dll");
    g_exeBase = (BYTE*)0x400000;


    const wchar_t** pVersion = &g_versionString;
    PatchBytes(g_gameDll + 0xE4BB2, &pVersion, 4);


    if (g_cfg.fixRadioCalls)
    {
        g_radioImport = *(DWORD*)(g_exeBase + 0xE4000);
        g_radioReturn = (DWORD)(g_exeBase + 0x68F2);

        BYTE callStub[6] = { 0xE8, 0, 0, 0, 0, 0x90 };
        *(DWORD*)(callStub + 1) = (DWORD)&RadioCallStub - (DWORD)(g_exeBase + 0x68EC) - 5;
        PatchBytes(g_exeBase + 0x68EC, callStub, 6);

        BYTE jmpInd[6] = { 0xFF, 0x25, 0, 0, 0, 0 };
        *(DWORD*)(jmpInd + 2) = (DWORD)&g_radioJumpTarget;
        PatchBytes(g_exeBase + 0x6907, jmpInd, 6);

        BYTE jmpShort[2] = { 0xEB, 0x13 };
        PatchBytes(g_exeBase + 0x68F2, jmpShort, 2);
    }


    if (g_cfg.fixSound)
    {
        PtenSetSoundDisabled(false);
        GUID guid;
        if (FAILED(GetDeviceID(&DSDEVID_DefaultPlayback, &guid)))
        {
            PtenSetSoundDisabled(true);
        }
        else if (FAILED(GetDeviceID(&DSDEVID_DefaultCapture, &guid)))
        {

            PatchFill(g_logsDll + 0x11498B, 0x7E, 1);
            PatchFill(g_logsDll + 0x119E3A, 0x90, 5);
            PatchFill(g_logsDll + 0x119EBE, 0x90, 11);
        }
    }


    if (g_cfg.allowMultipleInstances)
    {
        BYTE jmp[5] = { 0xE9, 0xA8, 0x00, 0x00, 0x00 };
        PatchBytes(g_exeBase + 0x6FD1, jmp, 5);
    }


    if (g_cfg.fasterMenu)
    {
        BYTE code[17] = { 0xB8, 0x40, 0x42, 0x0F, 0x00,
                          0x83, 0xC4, 0x0C,
                          0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        PatchBytes(g_gameDll + 0xE9F25, code, sizeof(code));
    }


    if (g_cfg.skipIntro)
    {
        PatchFill((void*)0x407221, 0x90, 5);
        PatchFill((void*)0x407236, 0x90, 5);
    }


    if (g_cfg.unlockBlood)
    {
        PatchFill(g_gameDll + 0x10EEF0, 0xEB, 1);
        PatchFill(g_gameDll + 0x10EEC8, 0xEB, 1);
    }


    if (g_cfg.disablePlayerLods)
        PatchFill(g_logsDll + 0xE6D0A, 0xEB, 1);


    if (g_cfg.highlightBullets)
    {
        BYTE code[14] = { 0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90 };
        g_pktReturn = g_gameDll + 0x15CD3C;
        *(DWORD*)(code + 1) = (DWORD)&BulletPacketStub - (DWORD)(g_gameDll + 0x15CD2E) - 5;
        PatchBytes(g_gameDll + 0x15CD2E, code, sizeof(code));
    }


    g_origRegWriteString  = g_gameDll + 0x237C0;
    g_origRegReadString   = g_gameDll + 0x238A0;
    g_origRegQuerySize    = g_gameDll + 0x23710;
    g_origGetVideoOpt     = GetProcAddress((HMODULE)g_logsDll, "?REN_GetVideoOpt@@YAPAUs_REN_VideoOpt@@XZ");
    g_origLogsFuncA       = g_logsDll + 0x8EC80;
    g_origLogsFuncB       = g_logsDll + 0x8ED20;
    g_origCreateDirForFile = GetProcAddress((HMODULE)g_logsDll, "?COM_CreateDirForFile@@YAXPAD@Z");
    g_origDirect3DCreate8 = GetProcAddress(LoadLibraryA("d3d8.dll"), "Direct3DCreate8");

    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());

    if (g_cfg.fixNameFilterReset)
    {
        PatchFill(g_gameDll + 0x102104, 0xEB, 1);
        PatchFill(g_gameDll + 0x1021AC, 0xEB, 1);
        DetourAttach(&g_origRegWriteString, (void*)Hook_RegWriteString);
        DetourAttach(&g_origRegReadString,  (void*)Hook_RegReadString);
        DetourAttach(&g_origRegQuerySize,   (void*)Hook_RegQuerySize);
    }

    DetourAttach(&g_origDirect3DCreate8, (void*)Hook_Direct3DCreate8);

    if (g_cfg.blockCaretInConsole)
        DetourAttach(&(PVOID&)g_origSetWindowLongA, (void*)Hook_SetWindowLongA);

    if (g_cfg.disablePlayerLods)
        DetourAttach(&g_origGetVideoOpt, (void*)Hook_GetVideoOpt);

    DetourAttach(&g_origLogsFuncA, (void*)Hook_LogsFuncA);
    DetourAttach(&g_origLogsFuncB, (void*)Hook_LogsFuncB);
    DetourAttach(&g_origCreateDirForFile, (void*)Hook_CreateDirForFile);

    DetourTransactionCommit();
}


BOOL WINAPI Hook_FreeLibrary(HMODULE hLibModule)
{
    if (hLibModule != g_hSelf)
        return g_origFreeLibrary(hLibModule);

    if (!g_initialized)
    {
        InitVCStarter();
        _beginthreadex(NULL, 0, BulletLinesThread, NULL, 0, NULL);
        g_initialized = true;
    }
    return TRUE;
}


BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH && GetModuleHandleA("vcded.exe") == NULL)
    {
        g_hSelf = hModule;
        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        DetourAttach(&(PVOID&)g_origFreeLibrary, (void*)Hook_FreeLibrary);
        DetourTransactionCommit();
    }
    return TRUE;
}
