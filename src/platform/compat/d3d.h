#ifndef NOAH_COMPAT_D3D_H
#define NOAH_COMPAT_D3D_H
#include "ddraw.h"
#include "d3dtypes.h"

struct IDirect3D7;
struct IDirect3DDevice7;
typedef IDirect3D7* LPDIRECT3D7;
typedef IDirect3DDevice7* LPDIRECT3DDEVICE7;

#define D3D_OK S_OK

// Direct3D 6 types
struct IDirect3D3;
struct IDirect3DDevice3;
struct IDirect3DTexture2;
struct IDirect3DViewport3;
struct IDirect3DMaterial3;
typedef IDirect3D3* LPDIRECT3D3;
typedef IDirect3DDevice3* LPDIRECT3DDEVICE3;
typedef IDirect3DTexture2* LPDIRECT3DTEXTURE2;
typedef IDirect3DViewport3* LPDIRECT3DVIEWPORT3;
typedef IDirect3DMaterial3* LPDIRECT3DMATERIAL3;

#define D3DFVF_TLVERTEX 0x1C4
#define D3DFVF_LVERTEX  0x1C2
#define D3DFVF_VERTEX   0x112
#define D3DPT_TRIANGLELIST 4
#define D3DPT_TRIANGLESTRIP 5
#define D3DPT_TRIANGLEFAN 6
#define D3DPT_LINELIST 2
#define D3DPT_LINESTRIP 3
#define D3DPT_POINTLIST 1
#define D3DTSS_MINFILTER 17
#define D3DTSS_MAGFILTER 16
#define D3DRENDERSTATE_ALPHATESTENABLE 15
#define D3DRENDERSTATE_ALPHABLENDENABLE 27
#define D3DRENDERSTATE_SRCBLEND 19
#define D3DRENDERSTATE_DESTBLEND 20
#define D3DRENDERSTATE_ZENABLE 7
#define D3DRENDERSTATE_ZWRITEENABLE 14
#define D3DRENDERSTATE_FOGENABLE 28

struct D3DDEVICEDESC {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dcmColorModel;
    DWORD dwDevCaps;
    DWORD dwDeviceRenderBitDepth;
    DWORD dwDeviceZBufferBitDepth;
    DWORD dwMinTextureWidth;
    DWORD dwMinTextureHeight;
    DWORD dwMaxTextureWidth;
    DWORD dwMaxTextureHeight;
    DWORD dwMaxTextureRepeat;
    DWORD dwMaxTextureAspectRatio;
    DWORD dwMaxAnisotropy;
};
typedef D3DDEVICEDESC* LPD3DDEVICEDESC;

#endif
