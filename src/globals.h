#pragma once
#include <windows.h>
#include <vector>

extern HMODULE g_hSelf;
extern BYTE*   g_gameDll;
extern BYTE*   g_logsDll;
extern BYTE*   g_exeBase;

extern volatile bool g_screenshotPending;


struct BulletLineVertex { float x, y, z; DWORD color; };
struct BulletLine       { BulletLineVertex a, b; };

extern CRITICAL_SECTION      g_linesLock;
extern std::vector<BulletLine> g_lines;
extern std::vector<DWORD>    g_lineTimes;
extern volatile bool         g_linesDirty;
extern volatile bool         g_isSpectator;
extern volatile LONG         g_watchedPlayerId;

void AddBulletLine(const float from[3], const float to[3]);
unsigned __stdcall BulletLinesThread(void*);
