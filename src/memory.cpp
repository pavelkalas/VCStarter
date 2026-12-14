#include "memory.h"
#include <fstream>
#include <vector>

void PatchFill(void* address, BYTE value, unsigned count)
{
    std::vector<BYTE> bytes;
    for (unsigned i = 0; i < count; ++i)
        bytes.push_back(value);
    WriteProcessMemory(GetCurrentProcess(), address, bytes.data(), bytes.size(), NULL);
}


static DWORD s_crcTable[256];
static void InitCrcTable()
{
    for (DWORD i = 0; i < 256; ++i)
    {
        DWORD c = i;
        for (int k = 0; k < 8; ++k)
            c = (c & 1) ? (0xEDB88320 ^ (c >> 1)) : (c >> 1);
        s_crcTable[i] = c;
    }
}

DWORD FileCrc32(const std::string& path)
{
    std::ifstream f(path.c_str(), std::ios::in | std::ios::binary);
    if (f.fail())
        return 0;

    f.seekg(0, std::ios::end);
    unsigned size = (unsigned)f.tellg();
    f.seekg(0, std::ios::beg);
    if (size == 0)
    {
        f.close();
        return 0;
    }

    BYTE* data = new BYTE[size];
    f.read(reinterpret_cast<char*>(data), size);
    f.close();

    if (!s_crcTable[1]) InitCrcTable();
    DWORD crc = 0xFFFFFFFF;
    for (unsigned i = 0; i < size; ++i)
        crc = (crc >> 8) ^ s_crcTable[(data[i] ^ crc) & 0xFF];
    delete[] data;
    return ~crc;
}
