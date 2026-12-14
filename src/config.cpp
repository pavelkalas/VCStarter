#include "config.h"
#include <fstream>

VCStarterConfig g_cfg;

static void FatalError(const char* text)
{
    MessageBoxA(NULL, text, "VCStarter: Error", MB_ICONERROR | MB_TOPMOST);
    TerminateProcess(GetCurrentProcess(), 0);
}


void LoadConfig()
{
    std::ifstream f("VCStarter.cfg2", std::ios::in | std::ios::binary);
    if (f.fail())
        FatalError("Configuration file not found!\n"
                   "Please use VCStarterConfig.exe first to configure options.");

    f.seekg(0, std::ios::end);
    if ((unsigned)f.tellg() < sizeof(VCStarterConfig))
    {
        f.close();
        FatalError("Incomplete configuration file!\n"
                   "Please use VCStarterConfig.exe to reconfigure options.");
    }

    f.seekg(0, std::ios::beg);
    f.read(reinterpret_cast<char*>(&g_cfg), 19);
    g_cfg.fpsLimit = static_cast<BYTE>(f.get());
    if (f.fail())
        FatalError("Failed to load configuration file!");
    f.close();
}


void PtenSetSoundDisabled(bool disabled)
{
    std::fstream f("cfg\\pten.cfg", std::ios::in | std::ios::binary);
    if (f.fail())
        return;

    f.seekg(0, std::ios::end);
    std::streamoff size = f.tellg();
    f.seekg(0, std::ios::beg);
    if (size == sizeof(PtenCfg))
    {
        PtenCfg pten;
        f.read(reinterpret_cast<char*>(&pten), sizeof(pten));
        f.close();
        if (!f.fail())
        {
            pten.soundDisabled = disabled;
            f.open("cfg\\pten.cfg", std::ios::out | std::ios::binary);
            if (!f.fail())
                f.write(reinterpret_cast<const char*>(&pten), sizeof(pten));
        }
    }
    f.close();
}
