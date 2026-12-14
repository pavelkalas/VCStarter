#pragma once
#include <windows.h>
#include <string>


void PatchFill(void* address, BYTE value, unsigned count);


inline void PatchBytes(void* address, const void* data, SIZE_T size)
{
    WriteProcessMemory(GetCurrentProcess(), address, data, size, NULL);
}


DWORD FileCrc32(const std::string& path);
