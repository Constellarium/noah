#ifndef NOAH_COMPAT_D3DTYPES_H
#define NOAH_COMPAT_D3DTYPES_H
#include "windows.h"

typedef float D3DVALUE;
typedef DWORD D3DCOLOR;
typedef DWORD D3DFIXED;

struct D3DVECTOR {
    D3DVALUE x, y, z;
};
typedef D3DVECTOR* LPD3DVECTOR;

struct D3DMATRIX {
    union {
        struct {
            D3DVALUE _11, _12, _13, _14;
            D3DVALUE _21, _22, _23, _24;
            D3DVALUE _31, _32, _33, _34;
            D3DVALUE _41, _42, _43, _44;
        };
        D3DVALUE m[4][4];
    };
};
typedef D3DMATRIX* LPD3DMATRIX;

struct D3DTLVERTEX {
    D3DVALUE sx, sy, sz, rhw;
    D3DCOLOR color;
    D3DCOLOR specular;
    D3DVALUE tu, tv;
};
typedef D3DTLVERTEX* LPD3DTLVERTEX;

struct D3DLVERTEX {
    D3DVALUE x, y, z;
    DWORD dwReserved;
    D3DCOLOR color;
    D3DCOLOR specular;
    D3DVALUE tu, tv;
};

struct D3DVERTEX {
    D3DVALUE x, y, z;
    D3DVALUE nx, ny, nz;
    D3DVALUE tu, tv;
};

struct D3DVIEWPORT7 {
    DWORD dwX;
    DWORD dwY;
    DWORD dwWidth;
    DWORD dwHeight;
    D3DVALUE dvMinZ;
    D3DVALUE dvMaxZ;
};

struct D3DRECT {
    LONG x1, y1, x2, y2;
};

#define RGBA_MAKE(r, g, b, a) ((D3DCOLOR)((((a) & 0xFF) << 24) | (((r) & 0xFF) << 16) | (((g) & 0xFF) << 8) | ((b) & 0xFF)))
#define RGB_MAKE(r, g, b) RGBA_MAKE((r), (g), (b), 0xFF)
#define RGBA_GETALPHA(rgb) (((rgb) >> 24) & 0xFF)
#define RGBA_GETRED(rgb) (((rgb) >> 16) & 0xFF)
#define RGBA_GETGREEN(rgb) (((rgb) >> 8) & 0xFF)
#define RGBA_GETBLUE(rgb) ((rgb) & 0xFF)

#endif
