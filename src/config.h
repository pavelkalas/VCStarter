#pragma once
#include <windows.h>




#pragma pack(push, 1)
struct VCStarterConfig
{
    BYTE unused00;
    BYTE unused01;
    BYTE fixRadioCalls;
    BYTE fixSound;
    BYTE blockCaretInConsole;
    BYTE allowMultipleInstances;
    BYTE improveTextureFiltering;
    BYTE fasterMenu;
    BYTE skipIntro;
    BYTE limitFps;
    BYTE fixNameFilterReset;
    BYTE unlockBlood;
    BYTE useDirect3D9;
    BYTE disablePlayerLods;
    BYTE fixZFighting;
    BYTE highlightBullets;
    BYTE msaa;
    BYTE fixMenuFlickering;
    BYTE correctAspectRatio;
    BYTE fpsLimit;
};
#pragma pack(pop)
static_assert(sizeof(VCStarterConfig) == 20, "cfg2 must be 20 bytes");

extern VCStarterConfig g_cfg;


#pragma pack(push, 1)
struct PtenCfg
{
    DWORD unk00;
    DWORD adapter;
    DWORD unk08;
    DWORD unk0C;
    DWORD videoMode;
    DWORD unk14;
    DWORD unk18;
    DWORD videoReset;
    BYTE  unk20[0x0C];
    BYTE  soundDisabled;
    BYTE  unk2D[0x4C - 0x2D];
};
#pragma pack(pop)
static_assert(sizeof(PtenCfg) == 0x4C, "pten.cfg must be 0x4C bytes");

void LoadConfig();
void PtenSetSoundDisabled(bool disabled);
