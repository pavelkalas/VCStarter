#pragma once
#include <windows.h>


extern decltype(&FreeLibrary)    g_origFreeLibrary;
extern decltype(&SetWindowLongA) g_origSetWindowLongA;
extern void* g_origDirect3DCreate8;

extern void* g_origRegWriteString;
extern void* g_origRegReadString;
extern void* g_origRegQuerySize;
extern void* g_origGetVideoOpt;
extern void* g_origLogsFuncA;
extern void* g_origLogsFuncB;
extern void* g_origCreateDirForFile;


extern DWORD g_radioImport;
extern DWORD g_radioReturn;
extern DWORD g_radioJumpTarget;
void RadioCallStub();


extern void* g_pktReturn;
void BulletPacketStub();


BOOL WINAPI Hook_FreeLibrary(HMODULE hLibModule);
LONG WINAPI Hook_SetWindowLongA(HWND hWnd, int nIndex, LONG dwNewLong);
char  __cdecl Hook_RegWriteString(HKEY key, const char* name, const wchar_t* value);
char  __cdecl Hook_RegReadString(HKEY key, const char* name, BYTE* data, DWORD size);
BYTE  __cdecl Hook_RegQuerySize(HKEY key, const char* name, DWORD* pSize);
void* __cdecl Hook_GetVideoOpt();
int   __cdecl Hook_LogsFuncA(void* a, void* b, void* c);
int   __cdecl Hook_LogsFuncB(void* a, void* b, void* c);
void  __cdecl Hook_CreateDirForFile(char* path);
