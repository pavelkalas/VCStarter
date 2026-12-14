#include "d3d8to9.h"
#include "config.h"
#include "globals.h"
#include <detours.h>
#include <fstream>
#include <string>
#include <cstdio>
#include <cstring>

static const char* const kD3D9Error = "Direct3D 9 Error";




static HRESULT Unsupported(const char* method)
{
    MessageBoxA(NULL, method, kD3D9Error, MB_ICONERROR | MB_TOPMOST);
    return D3DERR_INVALIDCALL;
}

static void FatalError(const char* text)
{
    MessageBoxA(NULL, text, "VCStarter: Error", MB_ICONERROR | MB_TOPMOST);
    TerminateProcess(GetCurrentProcess(), 0);
}

static inline IDirect3DSurface9*  Unwrap(IDirect3DSurface8* s)      { return static_cast<HookIDirect3DSurface8*>(s)->surf9; }
static inline IDirect3DTexture9*  Unwrap(IDirect3DBaseTexture8* t) { return static_cast<HookIDirect3DTexture8*>(static_cast<IDirect3DTexture8*>(t))->tex9; }
static inline IDirect3DVertexBuffer9* Unwrap(IDirect3DVertexBuffer8* b) { return static_cast<HookIDirect3DVertexBuffer8*>(b)->buf9; }
static inline IDirect3DIndexBuffer9*  Unwrap(IDirect3DIndexBuffer8* b)  { return static_cast<HookIDirect3DIndexBuffer8*>(b)->buf9; }




HRESULT HookIDirect3D8::QueryInterface(REFIID riid, void** ppv) { return d3d9->QueryInterface(riid, ppv); }
ULONG   HookIDirect3D8::AddRef()  { return d3d9->AddRef(); }
ULONG   HookIDirect3D8::Release() { ULONG r = d3d9->Release(); if (r == 0) delete this; return r; }

HRESULT HookIDirect3D8::RegisterSoftwareDevice(void*) { return Unsupported("RegisterSoftwareDevice"); }
UINT    HookIDirect3D8::GetAdapterCount() { return d3d9->GetAdapterCount(); }


HRESULT HookIDirect3D8::GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER8* p)
{
    D3DADAPTER_IDENTIFIER9 id9;
    HRESULT hr = d3d9->GetAdapterIdentifier(Adapter, Flags, &id9);
    if (SUCCEEDED(hr))
    {
        memcpy(p->Driver, id9.Driver, sizeof(p->Driver));
        memcpy(p->Description, id9.Description, sizeof(p->Description));
        p->DriverVersion    = id9.DriverVersion;
        p->VendorId         = id9.VendorId;
        p->DeviceId         = id9.DeviceId;
        p->SubSysId         = id9.SubSysId;
        p->Revision         = id9.Revision;
        p->DeviceIdentifier = id9.DeviceIdentifier;
        p->WHQLLevel        = id9.WHQLLevel;
    }
    return hr;
}


UINT    HookIDirect3D8::GetAdapterModeCount(UINT Adapter) { return d3d9->GetAdapterModeCount(Adapter, D3DFMT_X8R8G8B8); }
HRESULT HookIDirect3D8::EnumAdapterModes(UINT Adapter, UINT Mode, D3DDISPLAYMODE* pMode) { return d3d9->EnumAdapterModes(Adapter, D3DFMT_X8R8G8B8, Mode, pMode); }
HRESULT HookIDirect3D8::GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE* pMode) { return d3d9->GetAdapterDisplayMode(Adapter, pMode); }
HRESULT HookIDirect3D8::CheckDeviceType(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, BOOL) { return Unsupported("CheckDeviceType"); }
HRESULT HookIDirect3D8::CheckDeviceFormat(UINT a, D3DDEVTYPE t, D3DFORMAT af, DWORD u, D3DRESOURCETYPE r, D3DFORMAT cf) { return d3d9->CheckDeviceFormat(a, t, af, u, r, cf); }
HRESULT HookIDirect3D8::CheckDeviceMultiSampleType(UINT, D3DDEVTYPE, D3DFORMAT, BOOL, D3DMULTISAMPLE_TYPE) { return Unsupported("CheckDeviceMultiSampleType"); }
HRESULT HookIDirect3D8::CheckDepthStencilMatch(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, D3DFORMAT) { return Unsupported("CheckDepthStencilMatch"); }
HRESULT HookIDirect3D8::GetDeviceCaps(UINT, D3DDEVTYPE, D3DCAPS8*) { return Unsupported("GetDeviceCaps"); }
HMONITOR HookIDirect3D8::GetAdapterMonitor(UINT)
{
    MessageBoxA(NULL, "GetAdapterMonitor", kD3D9Error, MB_ICONERROR | MB_TOPMOST);
    return (HMONITOR)-1;
}


static void* g_pd3d8AspectFunc;


static __declspec(naked) void Hook_Pd3d8Aspect()
{
    __asm
    {
        mov     eax, g_gameDll
        xorps   xmm0, xmm0
        comiss  xmm0, dword ptr [eax + 0x777374]
        jb      call_original
        xor     eax, eax
        ret
    call_original:
        jmp     g_pd3d8AspectFunc
    }
}


HRESULT HookIDirect3D8::CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow,
                                     DWORD BehaviorFlags, D3DPRESENT_PARAMETERS8* pp8,
                                     IDirect3DDevice8** ppDevice)
{
    D3DPRESENT_PARAMETERS pp;
    pp.BackBufferWidth            = pp8->BackBufferWidth;
    pp.BackBufferHeight           = pp8->BackBufferHeight;
    pp.BackBufferFormat           = pp8->BackBufferFormat;
    pp.BackBufferCount            = 1;
    pp.MultiSampleType            = pp8->MultiSampleType;
    pp.MultiSampleQuality         = 0;
    pp.SwapEffect                 = D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow              = pp8->hDeviceWindow;
    pp.Windowed                   = pp8->Windowed;
    pp.EnableAutoDepthStencil     = pp8->EnableAutoDepthStencil;
    pp.AutoDepthStencilFormat     = pp8->AutoDepthStencilFormat;
    pp.Flags                      = pp8->Flags;
    pp.FullScreen_RefreshRateInHz = pp8->FullScreen_RefreshRateInHz;
    pp.PresentationInterval       = D3DPRESENT_INTERVAL_IMMEDIATE;

    DWORD magFilter = D3DTEXF_POINT, minFilter = D3DTEXF_POINT, mipFilter = D3DTEXF_POINT;
    DWORD maxAnisotropy = 1;


    if (g_cfg.improveTextureFiltering)
    {
        D3DCAPS9 caps;
        d3d9->GetDeviceCaps(Adapter, DeviceType, &caps);
        maxAnisotropy = caps.MaxAnisotropy;
        DWORD tf = caps.TextureFilterCaps;

        if (tf & D3DPTFILTERCAPS_MAGFANISOTROPIC)  magFilter = D3DTEXF_ANISOTROPIC;
        else if (tf & D3DPTFILTERCAPS_MAGFLINEAR)  magFilter = D3DTEXF_LINEAR;

        if (tf & D3DPTFILTERCAPS_MINFANISOTROPIC)  minFilter = D3DTEXF_ANISOTROPIC;
        else if (tf & D3DPTFILTERCAPS_MINFLINEAR)  minFilter = D3DTEXF_LINEAR;

        if (tf & D3DPTFILTERCAPS_MIPFLINEAR)       mipFilter = D3DTEXF_LINEAR;

        if (magFilter == D3DTEXF_POINT && minFilter == D3DTEXF_POINT && mipFilter == D3DTEXF_POINT)
            FatalError("Your graphics card doesn't support the \"Improve texture filtering\" option!\n"
                       "Please use VCStarterConfig.exe to disable it.");
    }


    if (g_cfg.fixZFighting)
    {
        pp.EnableAutoDepthStencil = TRUE;
        pp.AutoDepthStencilFormat = D3DFMT_D24S8;
        if (FAILED(d3d9->CheckDeviceFormat(Adapter, DeviceType, pp.BackBufferFormat,
                                           D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, D3DFMT_D24S8)))
            FatalError("Your graphics card doesn't support the \"Fix Z-fighting\" option!\n"
                       "Please use VCStarterConfig.exe to disable it.");
    }


    if (g_cfg.fixMenuFlickering)
    {
        pp.Flags &= ~D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
        if (g_cfg.msaa)
        {
            pp.MultiSampleType = D3DMULTISAMPLE_8_SAMPLES;
            if (FAILED(d3d9->CheckDeviceMultiSampleType(Adapter, DeviceType, pp.BackBufferFormat,
                                                        pp.Windowed, D3DMULTISAMPLE_8_SAMPLES, NULL)))
            {
                pp.MultiSampleType = D3DMULTISAMPLE_4_SAMPLES;
                if (FAILED(d3d9->CheckDeviceMultiSampleType(Adapter, DeviceType, pp.BackBufferFormat,
                                                            pp.Windowed, D3DMULTISAMPLE_4_SAMPLES, NULL)))
                    FatalError("Your graphics card doesn't support the \"Multisample Anti-Aliasing\" option!\n"
                               "Please use VCStarterConfig.exe to disable it.");
            }
        }
    }


    if (g_cfg.correctAspectRatio)
    {
        g_pd3d8AspectFunc = (BYTE*)GetModuleHandleA("pd3d8.dll") + 0x68D0;
        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        DetourAttach(&g_pd3d8AspectFunc, (void*)Hook_Pd3d8Aspect);
        DetourTransactionCommit();
    }


    DWORD flags = (BehaviorFlags & ~D3DCREATE_SOFTWARE_VERTEXPROCESSING) | D3DCREATE_HARDWARE_VERTEXPROCESSING;

    IDirect3DDevice9* dev9 = NULL;
    HRESULT hr = d3d9->CreateDevice(Adapter, DeviceType, hFocusWindow, flags, &pp, &dev9);
    if (FAILED(hr))
    {
        *ppDevice = NULL;
        return hr;
    }

    HookIDirect3DDevice8* dev = new HookIDirect3DDevice8(dev9, this);
    if (pp.MultiSampleType == D3DMULTISAMPLE_4_SAMPLES)
        dev->msaa4x = true;
    dev->magFilter     = magFilter;
    dev->minFilter     = minFilter;
    dev->mipFilter     = mipFilter;
    dev->maxAnisotropy = maxAnisotropy;
    dev->InitResources(pp.BackBufferWidth, pp.BackBufferHeight);

    *ppDevice = dev;
    return hr;
}




HRESULT HookIDirect3DSurface8::QueryInterface(REFIID riid, void** ppv) { return surf9->QueryInterface(riid, ppv); }
ULONG   HookIDirect3DSurface8::AddRef() { return surf9->AddRef(); }

ULONG   HookIDirect3DSurface8::Release()
{
    ULONG r = surf9->Release();
    if (r == 0 && !noDelete)
        delete this;
    return r;
}
HRESULT HookIDirect3DSurface8::GetDevice(IDirect3DDevice8**)                   { return Unsupported("GetDevice"); }
HRESULT HookIDirect3DSurface8::SetPrivateData(REFGUID, const void*, DWORD, DWORD) { return Unsupported("SetPrivateData"); }
HRESULT HookIDirect3DSurface8::GetPrivateData(REFGUID, void*, DWORD*)          { return Unsupported("GetPrivateData"); }
HRESULT HookIDirect3DSurface8::FreePrivateData(REFGUID)                        { return Unsupported("FreePrivateData"); }
HRESULT HookIDirect3DSurface8::GetContainer(REFIID, void**)                    { return Unsupported("GetContainer"); }

static void ConvertSurfaceDesc(const D3DSURFACE_DESC& d9, D3DSURFACE_DESC8* d8)
{
    d8->Format          = d9.Format;
    d8->Type            = d9.Type;
    d8->Usage           = d9.Usage;
    d8->Pool            = d9.Pool;
    d8->Size            = 0;
    d8->MultiSampleType = d9.MultiSampleType;
    d8->Width           = d9.Width;
    d8->Height          = d9.Height;
}


HRESULT HookIDirect3DSurface8::GetDesc(D3DSURFACE_DESC8* pDesc)
{
    D3DSURFACE_DESC d9;
    HRESULT hr = surf9->GetDesc(&d9);
    if (SUCCEEDED(hr))
        ConvertSurfaceDesc(d9, pDesc);
    return hr;
}
HRESULT HookIDirect3DSurface8::LockRect(D3DLOCKED_RECT* r, const RECT* rc, DWORD f) { return surf9->LockRect(r, rc, f); }
HRESULT HookIDirect3DSurface8::UnlockRect() { return surf9->UnlockRect(); }




HRESULT HookIDirect3DTexture8::QueryInterface(REFIID riid, void** ppv) { return tex9->QueryInterface(riid, ppv); }
ULONG   HookIDirect3DTexture8::AddRef()  { return tex9->AddRef(); }
ULONG   HookIDirect3DTexture8::Release() { ULONG r = tex9->Release(); if (r == 0) delete this; return r; }
HRESULT HookIDirect3DTexture8::GetDevice(IDirect3DDevice8**)                   { return Unsupported("GetDevice"); }
HRESULT HookIDirect3DTexture8::SetPrivateData(REFGUID, const void*, DWORD, DWORD) { return Unsupported("SetPrivateData"); }
HRESULT HookIDirect3DTexture8::GetPrivateData(REFGUID, void*, DWORD*)          { return Unsupported("GetPrivateData"); }
HRESULT HookIDirect3DTexture8::FreePrivateData(REFGUID)                        { return Unsupported("FreePrivateData"); }
DWORD   HookIDirect3DTexture8::SetPriority(DWORD)                              { return Unsupported("SetPriority"); }
DWORD   HookIDirect3DTexture8::GetPriority()                                   { return Unsupported("GetPriority"); }
void    HookIDirect3DTexture8::PreLoad() { MessageBoxA(NULL, "PreLoad", kD3D9Error, MB_ICONERROR | MB_TOPMOST); }
D3DRESOURCETYPE HookIDirect3DTexture8::GetType() { return tex9->GetType(); }
DWORD   HookIDirect3DTexture8::SetLOD(DWORD) { return Unsupported("SetLOD"); }
DWORD   HookIDirect3DTexture8::GetLOD()      { return Unsupported("GetLOD"); }
DWORD   HookIDirect3DTexture8::GetLevelCount() { return tex9->GetLevelCount(); }

HRESULT HookIDirect3DTexture8::GetLevelDesc(UINT Level, D3DSURFACE_DESC8* pDesc)
{
    D3DSURFACE_DESC d9;
    HRESULT hr = tex9->GetLevelDesc(Level, &d9);
    if (SUCCEEDED(hr))
        ConvertSurfaceDesc(d9, pDesc);
    return hr;
}
HRESULT HookIDirect3DTexture8::GetSurfaceLevel(UINT, IDirect3DSurface8**) { return Unsupported("GetSurfaceLevel"); }
HRESULT HookIDirect3DTexture8::LockRect(UINT l, D3DLOCKED_RECT* r, const RECT* rc, DWORD f) { return tex9->LockRect(l, r, rc, f); }
HRESULT HookIDirect3DTexture8::UnlockRect(UINT l) { return tex9->UnlockRect(l); }
HRESULT HookIDirect3DTexture8::AddDirtyRect(const RECT*) { return Unsupported("AddDirtyRect"); }




template <class B, class I, class D> HRESULT HookBuffer8<B, I, D>::GetDevice(IDirect3DDevice8**)                   { return Unsupported("GetDevice"); }
template <class B, class I, class D> HRESULT HookBuffer8<B, I, D>::SetPrivateData(REFGUID, const void*, DWORD, DWORD) { return Unsupported("SetPrivateData"); }
template <class B, class I, class D> HRESULT HookBuffer8<B, I, D>::GetPrivateData(REFGUID, void*, DWORD*)          { return Unsupported("GetPrivateData"); }
template <class B, class I, class D> HRESULT HookBuffer8<B, I, D>::FreePrivateData(REFGUID)                        { return Unsupported("FreePrivateData"); }
template <class B, class I, class D> DWORD   HookBuffer8<B, I, D>::SetPriority(DWORD)                              { return Unsupported("SetPriority"); }
template <class B, class I, class D> DWORD   HookBuffer8<B, I, D>::GetPriority()                                   { return Unsupported("GetPriority"); }
template <class B, class I, class D> void    HookBuffer8<B, I, D>::PreLoad() { MessageBoxA(NULL, "PreLoad", kD3D9Error, MB_ICONERROR | MB_TOPMOST); }
template <class B, class I, class D> HRESULT HookBuffer8<B, I, D>::GetDesc(D*)                                     { return Unsupported("GetDesc"); }

template struct HookBuffer8<IDirect3DVertexBuffer8, IDirect3DVertexBuffer9, D3DVERTEXBUFFER_DESC>;
template struct HookBuffer8<IDirect3DIndexBuffer8,  IDirect3DIndexBuffer9,  D3DINDEXBUFFER_DESC>;






HookIDirect3DDevice8::HookIDirect3DDevice8(IDirect3DDevice9* d, HookIDirect3D8* parent)
    : dev(d), d3d8(parent), defaultState(NULL), backTexture(NULL), backSurface(NULL),
      quadVB(NULL), lineVB(NULL), width(0), height(0),
      specSwitchTime(0), specSwitchPending(false), backTextureDirty(false),
      linePattern(0), msaa4x(false),
      magFilter(0), minFilter(0), mipFilter(0), maxAnisotropy(0)
{
    QueryPerformanceFrequency(&perfFreq);
    QueryPerformanceCounter(&lastFrame);
    frameTimeUs = (UINT)(1000.0 / (double)g_cfg.fpsLimit * 1000.0);
}

struct QuadVertex { float x, y, z, rhw, u, v; };


void HookIDirect3DDevice8::InitResources(UINT w, UINT h)
{
    width  = w;
    height = h;

    dev->CreateStateBlock(D3DSBT_ALL, &defaultState);
    dev->CreateTexture(w, h, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &backTexture, NULL);
    if (g_cfg.fixMenuFlickering)
    {
        IDirect3DSurface9* level0;
        backTexture->GetSurfaceLevel(0, &level0);
        backSurface.surf9 = level0;
    }


    const float fw = (float)w, fh = (float)h;
    const float z  = 0.99999988f;
    dev->CreateVertexBuffer(4 * sizeof(QuadVertex), D3DUSAGE_WRITEONLY, D3DFVF_XYZRHW | D3DFVF_TEX1,
                            D3DPOOL_MANAGED, &quadVB, NULL);
    QuadVertex* v;
    quadVB->Lock(0, 0, (void**)&v, 0);
    v[0] = { -0.5f,      fh - 0.5f, z, 1.0f, 0.0f, 1.0f };
    v[1] = { -0.5f,      -0.5f,     z, 1.0f, 0.0f, 0.0f };
    v[2] = { fw - 0.5f,  fh - 0.5f, z, 1.0f, 1.0f, 1.0f };
    v[3] = { fw - 0.5f,  -0.5f,     z, 1.0f, 1.0f, 0.0f };
    quadVB->Unlock();


    dev->CreateVertexBuffer(0xFFFF0, D3DUSAGE_WRITEONLY, D3DFVF_XYZ | D3DFVF_DIFFUSE,
                            D3DPOOL_MANAGED, &lineVB, NULL);

    if (g_cfg.improveTextureFiltering)
        for (DWORD i = 0; i < 8; ++i)
            dev->SetSamplerState(i, D3DSAMP_MAXANISOTROPY, maxAnisotropy);

    if (g_cfg.fixMenuFlickering && g_cfg.msaa)
        dev->SetRenderState(D3DRS_MULTISAMPLEANTIALIAS, TRUE);
}

HRESULT HookIDirect3DDevice8::QueryInterface(REFIID riid, void** ppv) { return dev->QueryInterface(riid, ppv); }
ULONG   HookIDirect3DDevice8::AddRef() { return dev->AddRef(); }


ULONG HookIDirect3DDevice8::Release()
{
    lineVB->Release();
    quadVB->Release();
    if (g_cfg.fixMenuFlickering)
        backSurface.Release();
    backTexture->Release();
    defaultState->Release();
    ULONG r = dev->Release();
    if (r == 0)
        delete this;
    return r;
}

HRESULT HookIDirect3DDevice8::TestCooperativeLevel()            { return dev->TestCooperativeLevel(); }
UINT    HookIDirect3DDevice8::GetAvailableTextureMem()          { return dev->GetAvailableTextureMem(); }
HRESULT HookIDirect3DDevice8::ResourceManagerDiscardBytes(DWORD) { return Unsupported("ResourceManagerDiscardBytes"); }


HRESULT HookIDirect3DDevice8::GetDirect3D(IDirect3D8** ppD3D8) { *ppD3D8 = d3d8; return D3D_OK; }


HRESULT HookIDirect3DDevice8::GetDeviceCaps(D3DCAPS8* pCaps)
{
    D3DCAPS9 caps9;
    HRESULT hr = dev->GetDeviceCaps(&caps9);
    if (SUCCEEDED(hr))
        memcpy(pCaps, &caps9, sizeof(D3DCAPS8));
    pCaps->MaxVertexBlendMatrixIndex = 126;
    return hr;
}

HRESULT HookIDirect3DDevice8::GetDisplayMode(D3DDISPLAYMODE* pMode) { return dev->GetDisplayMode(0, pMode); }
HRESULT HookIDirect3DDevice8::GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* p) { return dev->GetCreationParameters(p); }
HRESULT HookIDirect3DDevice8::SetCursorProperties(UINT x, UINT y, IDirect3DSurface8* s) { return dev->SetCursorProperties(x, y, Unwrap(s)); }
void    HookIDirect3DDevice8::SetCursorPosition(int, int, DWORD) { MessageBoxA(NULL, "SetCursorPosition", kD3D9Error, MB_ICONERROR | MB_TOPMOST); }
BOOL    HookIDirect3DDevice8::ShowCursor(BOOL bShow) { return dev->ShowCursor(bShow); }
HRESULT HookIDirect3DDevice8::CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS8*, IDirect3DSwapChain8**) { return Unsupported("CreateAdditionalSwapChain"); }


HRESULT HookIDirect3DDevice8::Reset(D3DPRESENT_PARAMETERS8* pp8)
{
    D3DPRESENT_PARAMETERS pp;
    pp.BackBufferWidth            = pp8->BackBufferWidth;
    pp.BackBufferHeight           = pp8->BackBufferHeight;
    pp.BackBufferFormat           = pp8->BackBufferFormat;
    pp.BackBufferCount            = 1;
    pp.MultiSampleType            = pp8->MultiSampleType;
    pp.MultiSampleQuality         = 0;
    pp.SwapEffect                 = D3DSWAPEFFECT_DISCARD;
    pp.hDeviceWindow              = pp8->hDeviceWindow;
    pp.Windowed                   = pp8->Windowed;
    pp.EnableAutoDepthStencil     = pp8->EnableAutoDepthStencil;
    pp.AutoDepthStencilFormat     = pp8->AutoDepthStencilFormat;
    pp.Flags                      = pp8->Flags;
    pp.FullScreen_RefreshRateInHz = pp8->FullScreen_RefreshRateInHz;
    pp.PresentationInterval       = D3DPRESENT_INTERVAL_IMMEDIATE;

    if (g_cfg.fixZFighting)
    {
        pp.EnableAutoDepthStencil = TRUE;
        pp.AutoDepthStencilFormat = D3DFMT_D24S8;
    }
    if (g_cfg.fixMenuFlickering)
    {
        pp.Flags &= ~D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
        if (g_cfg.msaa)
            pp.MultiSampleType = msaa4x ? D3DMULTISAMPLE_4_SAMPLES : D3DMULTISAMPLE_8_SAMPLES;
    }

    lineVB->Release();
    quadVB->Release();
    if (g_cfg.fixMenuFlickering)
        backSurface.Release();
    backTexture->Release();
    defaultState->Release();

    HRESULT hr = dev->Reset(&pp);
    if (SUCCEEDED(hr))
        InitResources(pp.BackBufferWidth, pp.BackBufferHeight);
    return hr;
}


HRESULT HookIDirect3DDevice8::Present(const RECT* pSourceRect, const RECT* pDestRect,
                                      HWND hDestWindowOverride, const RGNDATA* pDirtyRegion)
{

    if (g_cfg.highlightBullets)
    {
        BYTE* localPlayer = *(BYTE**)(g_gameDll + 0x7C0FA0);
        g_isSpectator = localPlayer && (localPlayer[0x0C] & 0x20);

        if (g_isSpectator)
        {

            if ((GetAsyncKeyState(VK_UP) & 0x8000) || (GetAsyncKeyState(VK_DOWN) & 0x8000))
            {
                specSwitchPending = true;
                specSwitchTime    = GetTickCount() + 300;
            }
            if (specSwitchPending && specSwitchTime < GetTickCount())
            {
                specSwitchPending = false;
                BYTE* spec = g_gameDll + 0x7AE320;
                int   idx  = *(int*)(spec + 0x28);
                InterlockedExchange(&g_watchedPlayerId, *(LONG*)(spec + 0x2C + idx * 0x14));
            }

            EnterCriticalSection(&g_linesLock);
            UINT lineCount = (UINT)g_lines.size();
            if (g_linesDirty)
            {
                g_linesDirty = false;
                if (lineCount)
                {
                    void* dst;
                    lineVB->Lock(0, 0, &dst, 0);
                    memcpy(dst, g_lines.data(), lineCount * sizeof(BulletLine));
                    lineVB->Unlock();
                }
            }
            LeaveCriticalSection(&g_linesLock);

            if (lineCount)
            {
                dev->BeginScene();
                IDirect3DStateBlock9* saved;
                dev->CreateStateBlock(D3DSBT_ALL, &saved);
                dev->SetRenderState(D3DRS_LIGHTING, FALSE);
                dev->SetRenderState(D3DRS_COLORVERTEX, TRUE);
                dev->SetRenderState(D3DRS_ZENABLE, TRUE);
                D3DMATRIX identity = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
                dev->SetTransform(D3DTS_WORLD, &identity);
                dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
                dev->SetStreamSource(0, lineVB, 0, sizeof(BulletLineVertex));
                for (DWORD i = 0; i < 8; ++i)
                    dev->SetTexture(i, NULL);
                dev->DrawPrimitive(D3DPT_LINELIST, 0, lineCount);
                saved->Apply();
                saved->Release();
                dev->EndScene();
            }
        }
    }



    if (g_cfg.limitFps &&
        (*(float*)(g_logsDll + 0xFA6958) <= 0.0f || *(float*)(g_logsDll + 0xFA6954) == 100.0f))
    {
        LARGE_INTEGER now;
        do
        {
            QueryPerformanceCounter(&now);
        } while ((UINT)(((double)(ULONGLONG)now.QuadPart - (double)(ULONGLONG)lastFrame.QuadPart)
                        / (double)(ULONGLONG)perfFreq.QuadPart * 1000000.0) < frameTimeUs);
        lastFrame = now;
    }

    return dev->Present(pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
}


HRESULT HookIDirect3DDevice8::GetBackBuffer(UINT BackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface8** ppBackBuffer)
{
    if (!g_screenshotPending)
    {
        if (g_cfg.fixMenuFlickering)
        {

            backTextureDirty = true;
            backSurface.AddRef();
            *ppBackBuffer = &backSurface;
            return D3D_OK;
        }

        IDirect3DSurface9* bb;
        HRESULT hr = dev->GetBackBuffer(0, BackBuffer, Type, &bb);
        if (FAILED(hr))
        {
            *ppBackBuffer = NULL;
            return hr;
        }
        backSurface.surf9 = bb;
        *ppBackBuffer = &backSurface;
        return hr;
    }



    g_screenshotPending = false;

    IDirect3DSurface9* bb;
    HRESULT hr = dev->GetBackBuffer(0, BackBuffer, Type, &bb);
    *ppBackBuffer = NULL;
    if (FAILED(hr))
        return hr;

    D3DSURFACE_DESC desc;
    bb->GetDesc(&desc);

    IDirect3DSurface9* rt;
    hr = dev->CreateRenderTarget(desc.Width, desc.Height, desc.Format, D3DMULTISAMPLE_NONE, 0, TRUE, &rt, NULL);
    if (FAILED(hr))
    {
        bb->Release();
        return hr;
    }

    hr = dev->StretchRect(bb, NULL, rt, NULL, D3DTEXF_NONE);
    bb->Release();
    if (FAILED(hr))
    {
        rt->Release();
        return hr;
    }

    *ppBackBuffer = new HookIDirect3DSurface8(rt);
    return hr;
}

HRESULT HookIDirect3DDevice8::GetRasterStatus(D3DRASTER_STATUS*) { return Unsupported("GetRasterStatus"); }
void    HookIDirect3DDevice8::SetGammaRamp(DWORD Flags, const D3DGAMMARAMP* pRamp) { dev->SetGammaRamp(0, Flags, pRamp); }
void    HookIDirect3DDevice8::GetGammaRamp(D3DGAMMARAMP*) { MessageBoxA(NULL, "GetGammaRamp", kD3D9Error, MB_ICONERROR | MB_TOPMOST); }


HRESULT HookIDirect3DDevice8::CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage,
                                            D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture8** ppTexture)
{
    IDirect3DTexture9* t;
    HRESULT hr = dev->CreateTexture(Width, Height, Levels, Usage, Format, Pool, &t, NULL);
    *ppTexture = FAILED(hr) ? NULL : new HookIDirect3DTexture8(t);
    return hr;
}

HRESULT HookIDirect3DDevice8::CreateVolumeTexture(UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DVolumeTexture8**) { return Unsupported("CreateVolumeTexture"); }
HRESULT HookIDirect3DDevice8::CreateCubeTexture(UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DCubeTexture8**) { return Unsupported("CreateCubeTexture"); }


HRESULT HookIDirect3DDevice8::CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool,
                                                 IDirect3DVertexBuffer8** ppVertexBuffer)
{
    IDirect3DVertexBuffer9* vb;
    HRESULT hr = dev->CreateVertexBuffer(Length, Usage & ~D3DUSAGE_SOFTWAREPROCESSING, FVF, Pool, &vb, NULL);
    *ppVertexBuffer = FAILED(hr) ? NULL : new HookIDirect3DVertexBuffer8(vb);
    return hr;
}


HRESULT HookIDirect3DDevice8::CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
                                                IDirect3DIndexBuffer8** ppIndexBuffer)
{
    IDirect3DIndexBuffer9* ib;
    HRESULT hr = dev->CreateIndexBuffer(Length, Usage, Format, Pool, &ib, NULL);
    *ppIndexBuffer = FAILED(hr) ? NULL : new HookIDirect3DIndexBuffer8(ib);
    return hr;
}

HRESULT HookIDirect3DDevice8::CreateRenderTarget(UINT, UINT, D3DFORMAT, D3DMULTISAMPLE_TYPE, BOOL, IDirect3DSurface8**) { return Unsupported("CreateRenderTarget"); }
HRESULT HookIDirect3DDevice8::CreateDepthStencilSurface(UINT, UINT, D3DFORMAT, D3DMULTISAMPLE_TYPE, IDirect3DSurface8**) { return Unsupported("CreateDepthStencilSurface"); }


HRESULT HookIDirect3DDevice8::CreateImageSurface(UINT Width, UINT Height, D3DFORMAT Format, IDirect3DSurface8** ppSurface)
{
    IDirect3DSurface9* s;
    HRESULT hr = dev->CreateOffscreenPlainSurface(Width, Height, Format, D3DPOOL_SYSTEMMEM, &s, NULL);
    *ppSurface = FAILED(hr) ? NULL : new HookIDirect3DSurface8(s);
    return hr;
}

HRESULT HookIDirect3DDevice8::CopyRects(IDirect3DSurface8*, const RECT*, UINT, IDirect3DSurface8*, const POINT*) { return Unsupported("CopyRects"); }
HRESULT HookIDirect3DDevice8::UpdateTexture(IDirect3DBaseTexture8* src, IDirect3DBaseTexture8* dst) { return dev->UpdateTexture(Unwrap(src), Unwrap(dst)); }
HRESULT HookIDirect3DDevice8::GetFrontBuffer(IDirect3DSurface8*)                     { return Unsupported("GetFrontBuffer"); }
HRESULT HookIDirect3DDevice8::SetRenderTarget(IDirect3DSurface8*, IDirect3DSurface8*) { return Unsupported("SetRenderTarget"); }
HRESULT HookIDirect3DDevice8::GetRenderTarget(IDirect3DSurface8**)                   { return Unsupported("GetRenderTarget"); }
HRESULT HookIDirect3DDevice8::GetDepthStencilSurface(IDirect3DSurface8**)            { return Unsupported("GetDepthStencilSurface"); }


HRESULT HookIDirect3DDevice8::BeginScene()
{
    HRESULT hr = dev->BeginScene();


    if (backTextureDirty)
    {
        backTextureDirty = false;
        IDirect3DStateBlock9* saved;
        dev->CreateStateBlock(D3DSBT_ALL, &saved);
        defaultState->Apply();
        dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
        dev->SetStreamSource(0, quadVB, 0, sizeof(QuadVertex));
        dev->SetTexture(0, backTexture);
        dev->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);
        saved->Apply();
        saved->Release();
    }

    if (g_cfg.improveTextureFiltering)
    {
        for (DWORD i = 0; i < 8; ++i)
        {
            dev->SetSamplerState(i, D3DSAMP_MAGFILTER, magFilter);
            dev->SetSamplerState(i, D3DSAMP_MINFILTER, minFilter);
            dev->SetSamplerState(i, D3DSAMP_MIPFILTER, mipFilter);
        }
    }
    return hr;
}

HRESULT HookIDirect3DDevice8::EndScene() { return dev->EndScene(); }
HRESULT HookIDirect3DDevice8::Clear(DWORD c, const D3DRECT* r, DWORD f, D3DCOLOR col, float z, DWORD s) { return dev->Clear(c, r, f, col, z, s); }
HRESULT HookIDirect3DDevice8::SetTransform(D3DTRANSFORMSTATETYPE s, const D3DMATRIX* m) { return dev->SetTransform(s, m); }
HRESULT HookIDirect3DDevice8::GetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX*)           { return Unsupported("GetTransform"); }
HRESULT HookIDirect3DDevice8::MultiplyTransform(D3DTRANSFORMSTATETYPE, const D3DMATRIX*) { return Unsupported("MultiplyTransform"); }
HRESULT HookIDirect3DDevice8::SetViewport(const D3DVIEWPORT8* v) { return dev->SetViewport(v); }
HRESULT HookIDirect3DDevice8::GetViewport(D3DVIEWPORT8*)         { return Unsupported("GetViewport"); }
HRESULT HookIDirect3DDevice8::SetMaterial(const D3DMATERIAL8* m) { return dev->SetMaterial(m); }
HRESULT HookIDirect3DDevice8::GetMaterial(D3DMATERIAL8*)         { return Unsupported("GetMaterial"); }
HRESULT HookIDirect3DDevice8::SetLight(DWORD i, const D3DLIGHT8* l) { return dev->SetLight(i, l); }
HRESULT HookIDirect3DDevice8::GetLight(DWORD, D3DLIGHT8*)        { return Unsupported("GetLight"); }
HRESULT HookIDirect3DDevice8::LightEnable(DWORD i, BOOL e)       { return dev->LightEnable(i, e); }
HRESULT HookIDirect3DDevice8::GetLightEnable(DWORD, BOOL*)       { return Unsupported("GetLightEnable"); }
HRESULT HookIDirect3DDevice8::SetClipPlane(DWORD, const float*)  { return Unsupported("SetClipPlane"); }
HRESULT HookIDirect3DDevice8::GetClipPlane(DWORD, float*)        { return Unsupported("GetClipPlane"); }


HRESULT HookIDirect3DDevice8::SetRenderState(D3DRENDERSTATETYPE State, DWORD Value)
{
    switch ((DWORD)State)
    {
    case D3D8_RS_LINEPATTERN:
    case D3D8_RS_ZVISIBLE:
    case D3D8_RS_EDGEANTIALIAS:
    case D3D8_RS_ZBIAS:
    case D3D8_RS_PATCHSEGMENTS:
    {
        char num[64];
        sprintf_s(num, sizeof(num), "%I64u", (__int64)(int)State);
        std::string msg = std::string("SetRenderState ") + num;
        MessageBoxA(NULL, msg.c_str(), kD3D9Error, MB_ICONERROR | MB_TOPMOST);
        return D3DERR_INVALIDCALL;
    }
    case D3D8_RS_SOFTWAREVERTEXPROCESSING:
        return dev->SetSoftwareVertexProcessing(FALSE);
    default:
        return dev->SetRenderState(State, Value);
    }
}


HRESULT HookIDirect3DDevice8::GetRenderState(D3DRENDERSTATETYPE State, DWORD* pValue)
{
    switch ((DWORD)State)
    {
    case D3D8_RS_LINEPATTERN:   *pValue = linePattern; return D3D_OK;
    case D3D8_RS_ZVISIBLE:
    case D3D8_RS_EDGEANTIALIAS:
    case D3D8_RS_ZBIAS:         *pValue = 0;           return D3D_OK;
    case D3D8_RS_SOFTWAREVERTEXPROCESSING:
        *pValue = dev->GetSoftwareVertexProcessing();
        return D3D_OK;
    case D3D8_RS_PATCHSEGMENTS: { float one = 1.0f; *pValue = *(DWORD*)&one; return D3D_OK; }
    default:
        return dev->GetRenderState(State, pValue);
    }
}


HRESULT HookIDirect3DDevice8::BeginStateBlock() { return dev->BeginStateBlock(); }
HRESULT HookIDirect3DDevice8::EndStateBlock(DWORD* pToken)
{
    IDirect3DStateBlock9* sb;
    HRESULT hr = dev->EndStateBlock(&sb);
    *pToken = (DWORD)sb;
    return hr;
}
HRESULT HookIDirect3DDevice8::ApplyStateBlock(DWORD Token)  { return ((IDirect3DStateBlock9*)Token)->Apply(); }
HRESULT HookIDirect3DDevice8::CaptureStateBlock(DWORD)      { return Unsupported("CaptureStateBlock"); }
HRESULT HookIDirect3DDevice8::DeleteStateBlock(DWORD Token) { ((IDirect3DStateBlock9*)Token)->Release(); return D3D_OK; }
HRESULT HookIDirect3DDevice8::CreateStateBlock(D3DSTATEBLOCKTYPE, DWORD*) { return Unsupported("CreateStateBlock"); }
HRESULT HookIDirect3DDevice8::SetClipStatus(const D3DCLIPSTATUS8*) { return Unsupported("SetClipStatus"); }
HRESULT HookIDirect3DDevice8::GetClipStatus(D3DCLIPSTATUS8*)       { return Unsupported("GetClipStatus"); }
HRESULT HookIDirect3DDevice8::GetTexture(DWORD, IDirect3DBaseTexture8**) { return Unsupported("GetTexture"); }


HRESULT HookIDirect3DDevice8::SetTexture(DWORD Stage, IDirect3DBaseTexture8* pTexture)
{
    return dev->SetTexture(Stage, pTexture ? Unwrap(pTexture) : NULL);
}

HRESULT HookIDirect3DDevice8::GetTextureStageState(DWORD, DWORD, DWORD*) { return Unsupported("GetTextureStageState"); }



HRESULT HookIDirect3DDevice8::SetTextureStageState(DWORD Stage, DWORD Type, DWORD Value)
{
    const bool filt = g_cfg.improveTextureFiltering != 0;
    switch (Type)
    {
    case D3D8_TSS_ADDRESSU:      return dev->SetSamplerState(Stage, D3DSAMP_ADDRESSU, Value);
    case D3D8_TSS_ADDRESSV:      return dev->SetSamplerState(Stage, D3DSAMP_ADDRESSV, Value);
    case D3D8_TSS_ADDRESSW:      return dev->SetSamplerState(Stage, D3DSAMP_ADDRESSW, Value);
    case D3D8_TSS_BORDERCOLOR:   return dev->SetSamplerState(Stage, D3DSAMP_BORDERCOLOR, Value);
    case D3D8_TSS_MAGFILTER:     return dev->SetSamplerState(Stage, D3DSAMP_MAGFILTER, filt ? magFilter : Value);
    case D3D8_TSS_MINFILTER:     return dev->SetSamplerState(Stage, D3DSAMP_MINFILTER, filt ? minFilter : Value);
    case D3D8_TSS_MIPFILTER:     return dev->SetSamplerState(Stage, D3DSAMP_MIPFILTER, filt ? mipFilter : Value);
    case D3D8_TSS_MIPMAPLODBIAS: return dev->SetSamplerState(Stage, D3DSAMP_MIPMAPLODBIAS, Value);
    case D3D8_TSS_MAXMIPLEVEL:   return dev->SetSamplerState(Stage, D3DSAMP_MAXMIPLEVEL, Value);
    case D3D8_TSS_MAXANISOTROPY: return dev->SetSamplerState(Stage, D3DSAMP_MAXANISOTROPY, Value);
    default:                     return dev->SetTextureStageState(Stage, (D3DTEXTURESTAGESTATETYPE)Type, Value);
    }
}


HRESULT HookIDirect3DDevice8::ValidateDevice(DWORD* pNumPasses)
{
    dev->SetFVF(D3DFVF_TEX1);
    return dev->ValidateDevice(pNumPasses);
}

HRESULT HookIDirect3DDevice8::GetInfo(DWORD, void*, DWORD)                  { return Unsupported("GetInfo"); }
HRESULT HookIDirect3DDevice8::SetPaletteEntries(UINT, const PALETTEENTRY*)  { return Unsupported("SetPaletteEntries"); }
HRESULT HookIDirect3DDevice8::GetPaletteEntries(UINT, PALETTEENTRY*)        { return Unsupported("GetPaletteEntries"); }
HRESULT HookIDirect3DDevice8::SetCurrentTexturePalette(UINT)                { return Unsupported("SetCurrentTexturePalette"); }
HRESULT HookIDirect3DDevice8::GetCurrentTexturePalette(UINT*)               { return Unsupported("GetCurrentTexturePalette"); }
HRESULT HookIDirect3DDevice8::DrawPrimitive(D3DPRIMITIVETYPE, UINT, UINT)   { return Unsupported("DrawPrimitive"); }


HRESULT HookIDirect3DDevice8::DrawIndexedPrimitive(D3DPRIMITIVETYPE Type, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount)
{
    return dev->DrawIndexedPrimitive(Type, 0, MinIndex, NumVertices, StartIndex, PrimitiveCount);
}

HRESULT HookIDirect3DDevice8::DrawPrimitiveUP(D3DPRIMITIVETYPE t, UINT c, const void* d, UINT s) { return dev->DrawPrimitiveUP(t, c, d, s); }
HRESULT HookIDirect3DDevice8::DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE, UINT, UINT, UINT, const void*, D3DFORMAT, const void*, UINT) { return Unsupported("DrawIndexedPrimitiveUP"); }


HRESULT HookIDirect3DDevice8::ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer8* pDestBuffer, DWORD Flags)
{
    return dev->ProcessVertices(SrcStartIndex, DestIndex, VertexCount, Unwrap(pDestBuffer), NULL, Flags);
}

HRESULT HookIDirect3DDevice8::CreateVertexShader(const DWORD*, const DWORD*, DWORD*, DWORD) { return Unsupported("CreateVertexShader"); }

HRESULT HookIDirect3DDevice8::SetVertexShader(DWORD Handle)                   { return dev->SetFVF(Handle); }
HRESULT HookIDirect3DDevice8::GetVertexShader(DWORD*)                         { return Unsupported("GetVertexShader"); }
HRESULT HookIDirect3DDevice8::DeleteVertexShader(DWORD)                       { return Unsupported("DeleteVertexShader"); }
HRESULT HookIDirect3DDevice8::SetVertexShaderConstant(DWORD, const void*, DWORD) { return Unsupported("SetVertexShaderConstant"); }
HRESULT HookIDirect3DDevice8::GetVertexShaderConstant(DWORD, void*, DWORD)    { return Unsupported("GetVertexShaderConstant"); }
HRESULT HookIDirect3DDevice8::GetVertexShaderDeclaration(DWORD, void*, DWORD*) { return Unsupported("GetVertexShaderDeclaration"); }
HRESULT HookIDirect3DDevice8::GetVertexShaderFunction(DWORD, void*, DWORD*)   { return Unsupported("GetVertexShaderFunction"); }


HRESULT HookIDirect3DDevice8::SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8* pStreamData, UINT Stride)
{
    return dev->SetStreamSource(StreamNumber, pStreamData ? Unwrap(pStreamData) : NULL, 0, Stride);
}

HRESULT HookIDirect3DDevice8::GetStreamSource(UINT, IDirect3DVertexBuffer8**, UINT*) { return Unsupported("GetStreamSource"); }


HRESULT HookIDirect3DDevice8::SetIndices(IDirect3DIndexBuffer8* pIndexData, UINT BaseVertexIndex)
{
    if (BaseVertexIndex != 0)
        MessageBoxA(NULL, "SetIndices", kD3D9Error, MB_ICONERROR | MB_TOPMOST);
    return dev->SetIndices(pIndexData ? Unwrap(pIndexData) : NULL);
}

HRESULT HookIDirect3DDevice8::GetIndices(IDirect3DIndexBuffer8**, UINT*)          { return Unsupported("GetIndices"); }
HRESULT HookIDirect3DDevice8::CreatePixelShader(const DWORD*, DWORD*)             { return Unsupported("CreatePixelShader"); }
HRESULT HookIDirect3DDevice8::SetPixelShader(DWORD)                               { return Unsupported("SetPixelShader"); }
HRESULT HookIDirect3DDevice8::GetPixelShader(DWORD*)                              { return Unsupported("GetPixelShader"); }
HRESULT HookIDirect3DDevice8::DeletePixelShader(DWORD)                            { return Unsupported("DeletePixelShader"); }
HRESULT HookIDirect3DDevice8::SetPixelShaderConstant(DWORD, const void*, DWORD)   { return Unsupported("SetPixelShaderConstant"); }
HRESULT HookIDirect3DDevice8::GetPixelShaderConstant(DWORD, void*, DWORD)         { return Unsupported("GetPixelShaderConstant"); }
HRESULT HookIDirect3DDevice8::GetPixelShaderFunction(DWORD, void*, DWORD*)        { return Unsupported("GetPixelShaderFunction"); }
HRESULT HookIDirect3DDevice8::DrawRectPatch(UINT, const float*, const D3DRECTPATCH_INFO*) { return Unsupported("DrawRectPatch"); }
HRESULT HookIDirect3DDevice8::DrawTriPatch(UINT, const float*, const D3DTRIPATCH_INFO*)   { return Unsupported("DrawTriPatch"); }
HRESULT HookIDirect3DDevice8::DeletePatch(UINT)                                   { return Unsupported("DeletePatch"); }




IDirect3D8* WINAPI Hook_Direct3DCreate8(UINT SDKVersion)
{

    IDirect3D8* d3d8 = new HookIDirect3D8(Direct3DCreate9(SDKVersion));


    std::fstream f("cfg\\pten.cfg", std::ios::in | std::ios::binary);
    if (!f.fail())
    {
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
                pten.unk0C = 0;

                UINT adapterCount = d3d8->GetAdapterCount();
                if (pten.adapter > adapterCount - 1)
                {
                    pten.adapter    = 0;
                    pten.videoReset = 1;
                }



                UINT modeCount = d3d8->GetAdapterModeCount(adapterCount);
                if (pten.videoMode > modeCount - 1)
                {
                    pten.videoMode  = 0;
                    pten.videoReset = 1;
                }

                f.open("cfg\\pten.cfg", std::ios::out | std::ios::binary);
                if (!f.fail())
                    f.write(reinterpret_cast<const char*>(&pten), sizeof(pten));
            }
        }
        f.close();
    }
    return d3d8;
}


static_assert(sizeof(HookIDirect3DDevice8)       == 0x68, "device layout");
static_assert(sizeof(HookIDirect3DSurface8)      == 0x0C, "surface layout");
static_assert(sizeof(HookIDirect3DTexture8)      == 0x08, "texture layout");
static_assert(sizeof(HookIDirect3DVertexBuffer8) == 0x08, "vb layout");
static_assert(sizeof(HookIDirect3D8)             == 0x08, "d3d8 layout");
