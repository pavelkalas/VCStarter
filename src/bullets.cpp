#include "globals.h"
#include "config.h"
#include <cstring>

CRITICAL_SECTION        g_linesLock;
std::vector<BulletLine> g_lines;
std::vector<DWORD>      g_lineTimes;
volatile bool           g_linesDirty;
volatile bool           g_isSpectator;
volatile LONG           g_watchedPlayerId;

static const DWORD kLineColor    = 0xFFFF00FF;
static const DWORD kLineLifetime = 3000;


struct BitReader
{
    const BYTE* data;
    unsigned    pos;
};


static void ReadBits(const BYTE* data, unsigned* bitPos, BYTE* out, unsigned bits)
{
    const BYTE* p      = data + (*bitPos >> 3);
    unsigned    avail  = 8 - (*bitPos & 7);
    unsigned    remain = bits;

    while (remain)
    {
        unsigned chunk = remain > 8 ? 8 : remain;
        remain -= chunk;

        BYTE value = 0;
        unsigned shift = 0;
        while (chunk)
        {
            unsigned take = chunk < avail ? chunk : avail;
            value |= ((*p >> (8 - avail)) & (0xFF >> (8 - take))) << shift;
            shift += take;
            avail -= take;
            chunk -= take;
            if (avail == 0)
            {
                ++p;
                avail = 8;
            }
        }
        *out++ = value;
    }
    *bitPos += bits;
}


static float ReadPackedFloat(BitReader* br)
{
    DWORD v = 0;
    ReadBits(br->data, &br->pos, (BYTE*)&v, 22);

    if (((v - 0x23) & 0x3FFFFF) == 0)
        return 0.0f;

    DWORD sign = v << 31;
    DWORD e5   = (v >> 1) & 0x1F;
    BYTE  exp  = (BYTE)((signed char)(e5 << 3) >> 3) + 0x80;
    DWORD mant = ((v >> 6) & 0xFFFF) << 7;

    DWORD bits = sign | ((DWORD)exp << 23) | mant;
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}



void AddBulletLine(const float from[3], const float to[3])
{
    EnterCriticalSection(&g_linesLock);
    BulletLine line;
    line.a.x = from[0]; line.a.y = from[1]; line.a.z = from[2]; line.a.color = kLineColor;
    line.b.x = to[0];   line.b.y = to[1];   line.b.z = to[2];   line.b.color = kLineColor;
    g_lines.push_back(line);
    g_lineTimes.push_back(GetTickCount());
    g_linesDirty = true;
    LeaveCriticalSection(&g_linesLock);
}


static void ExpireBulletLines()
{
    EnterCriticalSection(&g_linesLock);
    for (size_t i = 0; i < g_lineTimes.size(); )
    {
        if (GetTickCount() - g_lineTimes[i] > kLineLifetime)
        {
            g_lines.erase(g_lines.begin() + i);
            g_lineTimes.erase(g_lineTimes.begin() + i);
            g_linesDirty = true;
        }
        else
            ++i;
    }
    LeaveCriticalSection(&g_linesLock);
}


unsigned __stdcall BulletLinesThread(void*)
{
    for (;;)
    {
        if (g_cfg.highlightBullets && g_isSpectator)
            ExpireBulletLines();
        Sleep(200);
    }
}



const BYTE* g_pktData;
DWORD       g_pktSize;
DWORD       g_pktFlag;
void*       g_pktReturn;


static void ParseBulletPacket()
{
    if (g_pktFlag != 0 || g_pktSize < 20)
        return;

    BitReader br = { g_pktData, 0 };

    DWORD msgType = 0;
    ReadBits(br.data, &br.pos, (BYTE*)&msgType, 8);
    if (msgType != 0x10)
        return;

    DWORD playerId = 0;
    ReadBits(br.data, &br.pos, (BYTE*)&playerId, 13);
    if (playerId != (DWORD)g_watchedPlayerId)
        return;

    BYTE weapon;
    ReadBits(br.data, &br.pos, &weapon, 5);

    float pos[3], dir[3];
    pos[0] = ReadPackedFloat(&br);
    pos[1] = ReadPackedFloat(&br);
    pos[2] = ReadPackedFloat(&br);
    dir[0] = ReadPackedFloat(&br);
    dir[1] = ReadPackedFloat(&br);
    dir[2] = ReadPackedFloat(&br);

    float end[3] = { pos[0] + dir[0], pos[1] + dir[1], pos[2] + dir[2] };
    AddBulletLine(pos, end);
}



__declspec(naked) void BulletPacketStub()
{
    __asm
    {
        mov     g_pktData, ebx
        mov     g_pktSize, eax
        mov     esi, dword ptr [esp + 0x34]
        mov     g_pktFlag, esi
        pushad
        pushfd
        call    ParseBulletPacket
        popfd
        popad
        push    0
        push    0
        jmp     g_pktReturn
    }
}
