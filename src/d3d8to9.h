#pragma once
#include "d3d8_compat.h"

#define STDM(ret) virtual ret STDMETHODCALLTYPE


struct HookIDirect3D8 : public IDirect3D8
{
    IDirect3D9* d3d9;

    explicit HookIDirect3D8(IDirect3D9* d) : d3d9(d) {}

    STDM(HRESULT)  QueryInterface(REFIID riid, void** ppv);
    STDM(ULONG)    AddRef();
    STDM(ULONG)    Release();
    STDM(HRESULT)  RegisterSoftwareDevice(void*);
    STDM(UINT)     GetAdapterCount();
    STDM(HRESULT)  GetAdapterIdentifier(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER8* pIdentifier);
    STDM(UINT)     GetAdapterModeCount(UINT Adapter);
    STDM(HRESULT)  EnumAdapterModes(UINT Adapter, UINT Mode, D3DDISPLAYMODE* pMode);
    STDM(HRESULT)  GetAdapterDisplayMode(UINT Adapter, D3DDISPLAYMODE* pMode);
    STDM(HRESULT)  CheckDeviceType(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, BOOL);
    STDM(HRESULT)  CheckDeviceFormat(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, DWORD Usage, D3DRESOURCETYPE RType, D3DFORMAT CheckFormat);
    STDM(HRESULT)  CheckDeviceMultiSampleType(UINT, D3DDEVTYPE, D3DFORMAT, BOOL, D3DMULTISAMPLE_TYPE);
    STDM(HRESULT)  CheckDepthStencilMatch(UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, D3DFORMAT);
    STDM(HRESULT)  GetDeviceCaps(UINT, D3DDEVTYPE, D3DCAPS8*);
    STDM(HMONITOR) GetAdapterMonitor(UINT);
    STDM(HRESULT)  CreateDevice(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, DWORD BehaviorFlags, D3DPRESENT_PARAMETERS8* pPP, IDirect3DDevice8** ppDevice);
};


struct HookIDirect3DSurface8 : public IDirect3DSurface8
{
    IDirect3DSurface9* surf9;
    bool               noDelete;

    explicit HookIDirect3DSurface8(IDirect3DSurface9* s) : surf9(s), noDelete(s == NULL) {}

    STDM(HRESULT) QueryInterface(REFIID riid, void** ppv);
    STDM(ULONG)   AddRef();
    STDM(ULONG)   Release();
    STDM(HRESULT) GetDevice(IDirect3DDevice8**);
    STDM(HRESULT) SetPrivateData(REFGUID, const void*, DWORD, DWORD);
    STDM(HRESULT) GetPrivateData(REFGUID, void*, DWORD*);
    STDM(HRESULT) FreePrivateData(REFGUID);
    STDM(HRESULT) GetContainer(REFIID, void**);
    STDM(HRESULT) GetDesc(D3DSURFACE_DESC8* pDesc);
    STDM(HRESULT) LockRect(D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags);
    STDM(HRESULT) UnlockRect();
};


struct HookIDirect3DTexture8 : public IDirect3DTexture8
{
    IDirect3DTexture9* tex9;

    explicit HookIDirect3DTexture8(IDirect3DTexture9* t) : tex9(t) {}

    STDM(HRESULT) QueryInterface(REFIID riid, void** ppv);
    STDM(ULONG)   AddRef();
    STDM(ULONG)   Release();
    STDM(HRESULT) GetDevice(IDirect3DDevice8**);
    STDM(HRESULT) SetPrivateData(REFGUID, const void*, DWORD, DWORD);
    STDM(HRESULT) GetPrivateData(REFGUID, void*, DWORD*);
    STDM(HRESULT) FreePrivateData(REFGUID);
    STDM(DWORD)   SetPriority(DWORD);
    STDM(DWORD)   GetPriority();
    STDM(void)    PreLoad();
    STDM(D3DRESOURCETYPE) GetType();
    STDM(DWORD)   SetLOD(DWORD);
    STDM(DWORD)   GetLOD();
    STDM(DWORD)   GetLevelCount();
    STDM(HRESULT) GetLevelDesc(UINT Level, D3DSURFACE_DESC8* pDesc);
    STDM(HRESULT) GetSurfaceLevel(UINT, IDirect3DSurface8**);
    STDM(HRESULT) LockRect(UINT Level, D3DLOCKED_RECT* pLockedRect, const RECT* pRect, DWORD Flags);
    STDM(HRESULT) UnlockRect(UINT Level);
    STDM(HRESULT) AddDirtyRect(const RECT*);
};


template <class Base, class Inner, class Desc>
struct HookBuffer8 : public Base
{
    Inner* buf9;

    explicit HookBuffer8(Inner* b) : buf9(b) {}

    STDM(HRESULT) QueryInterface(REFIID riid, void** ppv) { return buf9->QueryInterface(riid, ppv); }
    STDM(ULONG)   AddRef()  { return buf9->AddRef(); }
    STDM(ULONG)   Release() { ULONG r = buf9->Release(); if (r == 0) delete this; return r; }
    STDM(HRESULT) GetDevice(IDirect3DDevice8**);
    STDM(HRESULT) SetPrivateData(REFGUID, const void*, DWORD, DWORD);
    STDM(HRESULT) GetPrivateData(REFGUID, void*, DWORD*);
    STDM(HRESULT) FreePrivateData(REFGUID);
    STDM(DWORD)   SetPriority(DWORD);
    STDM(DWORD)   GetPriority();
    STDM(void)    PreLoad();
    STDM(D3DRESOURCETYPE) GetType() { return buf9->GetType(); }
    STDM(HRESULT) Lock(UINT OffsetToLock, UINT SizeToLock, BYTE** ppbData, DWORD Flags)
    {
        return buf9->Lock(OffsetToLock, SizeToLock, reinterpret_cast<void**>(ppbData), Flags);
    }
    STDM(HRESULT) Unlock() { return buf9->Unlock(); }
    STDM(HRESULT) GetDesc(Desc*);
};

typedef HookBuffer8<IDirect3DVertexBuffer8, IDirect3DVertexBuffer9, D3DVERTEXBUFFER_DESC> HookIDirect3DVertexBuffer8;
typedef HookBuffer8<IDirect3DIndexBuffer8,  IDirect3DIndexBuffer9,  D3DINDEXBUFFER_DESC>  HookIDirect3DIndexBuffer8;


struct HookIDirect3DDevice8 : public IDirect3DDevice8
{
    IDirect3DDevice9*       dev;
    HookIDirect3D8*         d3d8;
    IDirect3DStateBlock9*   defaultState;
    IDirect3DTexture9*      backTexture;
    HookIDirect3DSurface8   backSurface;
    IDirect3DVertexBuffer9* quadVB;
    IDirect3DVertexBuffer9* lineVB;
    UINT                    width;
    UINT                    height;
    DWORD                   specSwitchTime;
    bool                    specSwitchPending;
    bool                    backTextureDirty;
    LARGE_INTEGER           lastFrame;
    LARGE_INTEGER           perfFreq;
    UINT                    frameTimeUs;
    DWORD                   linePattern;
    bool                    msaa4x;
    DWORD                   magFilter;
    DWORD                   minFilter;
    DWORD                   mipFilter;
    DWORD                   maxAnisotropy;

    HookIDirect3DDevice8(IDirect3DDevice9* d, HookIDirect3D8* parent);
    void InitResources(UINT w, UINT h);

    STDM(HRESULT) QueryInterface(REFIID riid, void** ppv);
    STDM(ULONG)   AddRef();
    STDM(ULONG)   Release();
    STDM(HRESULT) TestCooperativeLevel();
    STDM(UINT)    GetAvailableTextureMem();
    STDM(HRESULT) ResourceManagerDiscardBytes(DWORD);
    STDM(HRESULT) GetDirect3D(IDirect3D8** ppD3D8);
    STDM(HRESULT) GetDeviceCaps(D3DCAPS8* pCaps);
    STDM(HRESULT) GetDisplayMode(D3DDISPLAYMODE* pMode);
    STDM(HRESULT) GetCreationParameters(D3DDEVICE_CREATION_PARAMETERS* pParameters);
    STDM(HRESULT) SetCursorProperties(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface8* pCursorBitmap);
    STDM(void)    SetCursorPosition(int, int, DWORD);
    STDM(BOOL)    ShowCursor(BOOL bShow);
    STDM(HRESULT) CreateAdditionalSwapChain(D3DPRESENT_PARAMETERS8*, IDirect3DSwapChain8**);
    STDM(HRESULT) Reset(D3DPRESENT_PARAMETERS8* pPP);
    STDM(HRESULT) Present(const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion);
    STDM(HRESULT) GetBackBuffer(UINT BackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface8** ppBackBuffer);
    STDM(HRESULT) GetRasterStatus(D3DRASTER_STATUS*);
    STDM(void)    SetGammaRamp(DWORD Flags, const D3DGAMMARAMP* pRamp);
    STDM(void)    GetGammaRamp(D3DGAMMARAMP*);
    STDM(HRESULT) CreateTexture(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture8** ppTexture);
    STDM(HRESULT) CreateVolumeTexture(UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DVolumeTexture8**);
    STDM(HRESULT) CreateCubeTexture(UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, IDirect3DCubeTexture8**);
    STDM(HRESULT) CreateVertexBuffer(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer8** ppVertexBuffer);
    STDM(HRESULT) CreateIndexBuffer(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer8** ppIndexBuffer);
    STDM(HRESULT) CreateRenderTarget(UINT, UINT, D3DFORMAT, D3DMULTISAMPLE_TYPE, BOOL, IDirect3DSurface8**);
    STDM(HRESULT) CreateDepthStencilSurface(UINT, UINT, D3DFORMAT, D3DMULTISAMPLE_TYPE, IDirect3DSurface8**);
    STDM(HRESULT) CreateImageSurface(UINT Width, UINT Height, D3DFORMAT Format, IDirect3DSurface8** ppSurface);
    STDM(HRESULT) CopyRects(IDirect3DSurface8*, const RECT*, UINT, IDirect3DSurface8*, const POINT*);
    STDM(HRESULT) UpdateTexture(IDirect3DBaseTexture8* pSourceTexture, IDirect3DBaseTexture8* pDestinationTexture);
    STDM(HRESULT) GetFrontBuffer(IDirect3DSurface8*);
    STDM(HRESULT) SetRenderTarget(IDirect3DSurface8*, IDirect3DSurface8*);
    STDM(HRESULT) GetRenderTarget(IDirect3DSurface8**);
    STDM(HRESULT) GetDepthStencilSurface(IDirect3DSurface8**);
    STDM(HRESULT) BeginScene();
    STDM(HRESULT) EndScene();
    STDM(HRESULT) Clear(DWORD Count, const D3DRECT* pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil);
    STDM(HRESULT) SetTransform(D3DTRANSFORMSTATETYPE State, const D3DMATRIX* pMatrix);
    STDM(HRESULT) GetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX*);
    STDM(HRESULT) MultiplyTransform(D3DTRANSFORMSTATETYPE, const D3DMATRIX*);
    STDM(HRESULT) SetViewport(const D3DVIEWPORT8* pViewport);
    STDM(HRESULT) GetViewport(D3DVIEWPORT8*);
    STDM(HRESULT) SetMaterial(const D3DMATERIAL8* pMaterial);
    STDM(HRESULT) GetMaterial(D3DMATERIAL8*);
    STDM(HRESULT) SetLight(DWORD Index, const D3DLIGHT8* pLight);
    STDM(HRESULT) GetLight(DWORD, D3DLIGHT8*);
    STDM(HRESULT) LightEnable(DWORD Index, BOOL Enable);
    STDM(HRESULT) GetLightEnable(DWORD, BOOL*);
    STDM(HRESULT) SetClipPlane(DWORD, const float*);
    STDM(HRESULT) GetClipPlane(DWORD, float*);
    STDM(HRESULT) SetRenderState(D3DRENDERSTATETYPE State, DWORD Value);
    STDM(HRESULT) GetRenderState(D3DRENDERSTATETYPE State, DWORD* pValue);
    STDM(HRESULT) BeginStateBlock();
    STDM(HRESULT) EndStateBlock(DWORD* pToken);
    STDM(HRESULT) ApplyStateBlock(DWORD Token);
    STDM(HRESULT) CaptureStateBlock(DWORD);
    STDM(HRESULT) DeleteStateBlock(DWORD Token);
    STDM(HRESULT) CreateStateBlock(D3DSTATEBLOCKTYPE, DWORD*);
    STDM(HRESULT) SetClipStatus(const D3DCLIPSTATUS8*);
    STDM(HRESULT) GetClipStatus(D3DCLIPSTATUS8*);
    STDM(HRESULT) GetTexture(DWORD, IDirect3DBaseTexture8**);
    STDM(HRESULT) SetTexture(DWORD Stage, IDirect3DBaseTexture8* pTexture);
    STDM(HRESULT) GetTextureStageState(DWORD, DWORD, DWORD*);
    STDM(HRESULT) SetTextureStageState(DWORD Stage, DWORD Type, DWORD Value);
    STDM(HRESULT) ValidateDevice(DWORD* pNumPasses);
    STDM(HRESULT) GetInfo(DWORD, void*, DWORD);
    STDM(HRESULT) SetPaletteEntries(UINT, const PALETTEENTRY*);
    STDM(HRESULT) GetPaletteEntries(UINT, PALETTEENTRY*);
    STDM(HRESULT) SetCurrentTexturePalette(UINT);
    STDM(HRESULT) GetCurrentTexturePalette(UINT*);
    STDM(HRESULT) DrawPrimitive(D3DPRIMITIVETYPE, UINT, UINT);
    STDM(HRESULT) DrawIndexedPrimitive(D3DPRIMITIVETYPE Type, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount);
    STDM(HRESULT) DrawPrimitiveUP(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, const void* pVertexStreamZeroData, UINT VertexStreamZeroStride);
    STDM(HRESULT) DrawIndexedPrimitiveUP(D3DPRIMITIVETYPE, UINT, UINT, UINT, const void*, D3DFORMAT, const void*, UINT);
    STDM(HRESULT) ProcessVertices(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer8* pDestBuffer, DWORD Flags);
    STDM(HRESULT) CreateVertexShader(const DWORD*, const DWORD*, DWORD*, DWORD);
    STDM(HRESULT) SetVertexShader(DWORD Handle);
    STDM(HRESULT) GetVertexShader(DWORD*);
    STDM(HRESULT) DeleteVertexShader(DWORD);
    STDM(HRESULT) SetVertexShaderConstant(DWORD, const void*, DWORD);
    STDM(HRESULT) GetVertexShaderConstant(DWORD, void*, DWORD);
    STDM(HRESULT) GetVertexShaderDeclaration(DWORD, void*, DWORD*);
    STDM(HRESULT) GetVertexShaderFunction(DWORD, void*, DWORD*);
    STDM(HRESULT) SetStreamSource(UINT StreamNumber, IDirect3DVertexBuffer8* pStreamData, UINT Stride);
    STDM(HRESULT) GetStreamSource(UINT, IDirect3DVertexBuffer8**, UINT*);
    STDM(HRESULT) SetIndices(IDirect3DIndexBuffer8* pIndexData, UINT BaseVertexIndex);
    STDM(HRESULT) GetIndices(IDirect3DIndexBuffer8**, UINT*);
    STDM(HRESULT) CreatePixelShader(const DWORD*, DWORD*);
    STDM(HRESULT) SetPixelShader(DWORD);
    STDM(HRESULT) GetPixelShader(DWORD*);
    STDM(HRESULT) DeletePixelShader(DWORD);
    STDM(HRESULT) SetPixelShaderConstant(DWORD, const void*, DWORD);
    STDM(HRESULT) GetPixelShaderConstant(DWORD, void*, DWORD);
    STDM(HRESULT) GetPixelShaderFunction(DWORD, void*, DWORD*);
    STDM(HRESULT) DrawRectPatch(UINT, const float*, const D3DRECTPATCH_INFO*);
    STDM(HRESULT) DrawTriPatch(UINT, const float*, const D3DTRIPATCH_INFO*);
    STDM(HRESULT) DeletePatch(UINT);
};

#undef STDM


IDirect3D8* WINAPI Hook_Direct3DCreate8(UINT SDKVersion);
