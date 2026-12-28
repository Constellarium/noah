// RC.h - CRC, the renderer object.
//
// Only the members that the reconstructed files use are declared; the
// gaps are padding with the offset in the name.

#ifndef ARC_RC_H
#define ARC_RC_H

#include <vector>
#include <list>
#include <map>
#include "ScreenVertex.h"

struct IDirect3DTexture2;
struct IDirect3DDevice3;
struct IDirectDrawSurface4;

class CMatrix;
class C3dAnimNode;
class CTexture;
class CActRes;
class CSprRes;

class CBitmapRes;
class CSprFrame;
class CSprRgbaFrame;

// The projection's depth range. Every file that includes this header
// gets its own copy of the three constants (the same 12 bytes, 1000.0,
// 10.0 and 9.9999, open the .rdata of 58 object files), and code built
// with /Od loads them from memory instead of folding them. The depth function maps 1/rhw between NEAR_PLANE and
// FAR_PLANE to a depth of 0..1.
// TUs that need only these copies (no CRC) include PlaneConsts.h instead.
const float FAR_PLANE  = 1000.0f;   // 0063B000 in TU 1
const float CLIP_NEAR  = 10.0f;     // 0063B004
const float NEAR_PLANE = 9.9999f;   // 0063B008

// An out-of-line inline: the depth for a vertex from
// its rhw, 0..1 between NEAR_PLANE and FAR_PLANE. Out of range it gives
// CLIP_NEAR or FAR_PLANE (bug).
inline float __stdcall DepthFromRhw(float rhw)
{
    if (1.0f / rhw < NEAR_PLANE)
        return CLIP_NEAR;
    if (1.0f / rhw > FAR_PLANE)
        return FAR_PLANE;
    return FAR_PLANE / (FAR_PLANE - NEAR_PLANE) * (1.0f - NEAR_PLANE * rhw);
}

// One queued sprite piece for the depth-written sprite pass
// (0x28 bytes). C2dActor::Draw is the only producer.
struct CDepthSprite
{
    float      top;             // +0x00 screen rectangle
    float      left;            // +0x04 (left > right when mirrored)
    float      bottom;          // +0x08
    float      right;           // +0x0C
    float      rhw;             // +0x10 1 / (z - 2) at the feet
    float      rhwHead;         // +0x14 the same 10 units higher
    int        rotation;        // +0x18 whole degrees, 0 = none
    int        tinted;          // +0x1C non-zero: use `colour`
    DWORD      colour;          // +0x20 ARGB; the alpha byte becomes ALPHAREF
    CSprFrame* frame;           // +0x24 the palette frame to draw
};

// A ground shadow piece (0x20 bytes), queued at CRC+0x100.
struct CShadowPiece
{
    float      top;             // +0x00 screen rectangle
    float      left;            // +0x04
    float      bottom;          // +0x08
    float      right;           // +0x0C
    float      rhwBottom;       // +0x10
    float      rhwTop;          // +0x14
    DWORD      colour;          // +0x18 ARGB
    CSprFrame* frame;           // +0x1C
};

// A sprite layer piece (0x24 bytes) with a palette frame, queued at
// CRC+0x130 (opaque layers).
struct CSpritePiece
{
    float      top;             // +0x00 screen rectangle
    float      left;            // +0x04 (left > right when mirrored)
    float      bottom;          // +0x08
    float      right;           // +0x0C
    float      rhw;             // +0x10
    float      rhwHead;         // +0x14
    int        rotation;        // +0x18 whole degrees
    DWORD      colour;          // +0x1C ARGB
    CSprFrame* frame;           // +0x20
};

// The same with an RGBA frame, queued at CRC+0x120.
struct CRgbaPiece
{
    float      top;             // +0x00
    float      left;            // +0x04
    float      bottom;          // +0x08
    float      right;           // +0x0C
    float      rhw;             // +0x10
    float      rhwHead;         // +0x14
    int        rotation;        // +0x18
    DWORD      colour;          // +0x1C
    CSprRgbaFrame* frame;       // +0x20
};

// An overlay piece (0x24 bytes, the same layout as CRgbaPiece), queued at
// CRC+0x140 and drawn last. A separate type in the original: the effect
// file keeps its own vector<...>::push_back / insert copies
// instead of sharing fieldactors' CRgbaPiece ones.
struct COverlayPiece
{
    float      top;             // +0x00
    float      left;            // +0x04
    float      bottom;          // +0x08
    float      right;           // +0x0C
    float      rhw;             // +0x10
    float      rhwHead;         // +0x14
    int        rotation;        // +0x18
    DWORD      colour;          // +0x1C
    CSprRgbaFrame* frame;       // +0x20
};

// A rotated textured quad (0x20 bytes), queued at CRC+0x110 and drawn by
// DrawRotatedQuads. The particle renders produce it.
struct CTexQuad
{
    float      top;             // +0x00 screen rectangle
    float      left;            // +0x04
    float      bottom;          // +0x08
    float      right;           // +0x0C
    float      rhw;             // +0x10
    int        rotation;        // +0x14 whole degrees, 0 = none
    DWORD      colour;          // +0x18 ARGB
    CTexture*  tex;             // +0x1C
};

// One queued triangle: three projected vertices (0x60 bytes, FVF 0x1C4).
struct CMeshTri
{
    CScreenVertex v[3];
};

// Every textured queue below has its own triangle type: in the original
// each queue's map and vector code is a copy of its own (for example
// three operator[]/push_back pairs for the cut-out, alpha and
// white queues), so the element types were distinct
// even though all are three CScreenVertex. The highlight queue (+0x84)
// shares the blend queue's type.
struct CBlendTri : CMeshTri {};
struct CAlphaTri : CMeshTri {};
struct CWhiteTri : CMeshTri {};
struct CEffectTri : CMeshTri {};
struct CParticleTri : CMeshTri {};

// A queued alpha-tested triangle (0x64 bytes): the cut-out queue's
// element is four bytes longer than CMeshTri (DrawCutoutFaces steps
// 0x64 and its vector insert divides by 0x64).  Nothing reads or writes
// the trailing dword.
struct CCutoutTri
{
    CScreenVertex v[3];
    DWORD         extra;        // +0x60 never used
};

// An untextured triangle (0x48 bytes): three vertices without u/v.
struct CFlatVertex
{
    float sx, sy, sz, rhw;      // +0x00
    DWORD color;                // +0x10
    DWORD specular;             // +0x14
};

struct CFlatTri
{
    CFlatVertex v[3];
};

class CRC
{
public:
    // The eight software pixel loops. CRC itself leaves them pure (its
    // vtable is all _purecall); CRC565 and CRC555
    // fill them in for the two 16-bit pixel formats. There is
    // no virtual destructor.
    CRC();                          // 004426D6
    ~CRC();                         // 00442916; `delete` goes through the
                                    // scalar deleting destructor
    // The screen size, its centre and the projection factors.
    void SetSize(int width, int height);

    virtual int  SaveScreenshot(const char* path) = 0;                  // [0]
    virtual void DrawBitmap(int x, int y, CBitmapRes* bmp, int scale) = 0;  // [1]
    virtual void DrawOpacityBitmap(int x, int y, CBitmapRes* bmp,
                                   DWORD rgb, int scale) = 0;           // [2]
    // [3]: write the 220 x 180 save thumbnail (the .srs file).
    virtual int  SaveThumbnail(const char* path) = 0;
    // [4]: draw a thumbnail from a .srs file, or from memory if path is 0.
    virtual void DrawThumbnail(int x, int y, const char* path) = 0;
#if defined(ARC_FAMILY_2001)
    // The 2001 family orders the glyph slots differently: the
    // RotP glyph functions in another order, an inverted hanja slot, and no
    // DrawGlyph2. [5] jamo, [6] hangul, [7] hanja, [8] DrawGlyph1,
    // [9]-[12] byte-identical copies of [5]-[8], used by DrawStringInv.
    virtual void DrawGlyphJamo(int x, int y, int glyph,
                               int r, int g, int b, int clip) = 0;      // [5]
    virtual void DrawGlyphHangul(int x, int y, int glyph,
                                 int r, int g, int b, int clip) = 0;      // [6]
    virtual void DrawGlyphHanja(int x, int y, int glyph,
                                int r, int g, int b, int clip) = 0;      // [7]
    virtual void DrawGlyph1(int x, int y, int ch,
                            int r, int g, int b, int clip) = 0;      // [8]
    virtual void DrawGlyphJamoInv(int x, int y, int glyph,
                                  int r, int g, int b, int clip) = 0;      // [9]
    virtual void DrawGlyphHangulInv(int x, int y, int glyph,
                                    int r, int g, int b, int clip) = 0;      // [10]
    virtual void DrawGlyphHanjaInv(int x, int y, int glyph,
                                   int r, int g, int b, int clip) = 0;      // [11]
    virtual void DrawGlyph1Inv(int x, int y, int ch,
                               int r, int g, int b, int clip) = 0;      // [12]
#else
#if defined(ARC_RELEASE_ROTP)
    // RotP has five slots before the DVD
    // DrawGlyph2. [5] jamo, [6] hangul (arcfont),
    // [7] hanja. [8] and [9] are byte-identical copies of
    // [5] and [6]; [10] is DrawGlyph2, a copy of [7] (hanja buffer).
    // DrawString uses [5]-[7]; DrawGlyph1 is [11] at +0x2C.
    virtual void DrawGlyphJamo(int x, int y, int glyph,
                               int r, int g, int b, int clip) = 0;      // [5]
    virtual void DrawGlyphHangul(int x, int y, int glyph,
                                 int r, int g, int b, int clip) = 0;    // [6]
    virtual void DrawGlyphHanja(int x, int y, int glyph,
                                int r, int g, int b, int clip) = 0;     // [7]
    virtual void DrawGlyphJamoInv(int x, int y, int glyph,
                                  int r, int g, int b, int clip) = 0;   // [8]
    virtual void DrawGlyphHangulInv(int x, int y, int glyph,
                                    int r, int g, int b, int clip) = 0; // [9]
#endif
    virtual void DrawGlyph2(int x, int y, int glyph,
                            int r, int g, int b, int clip) = 0;         // [5] DVD; [10] RotP
    virtual void DrawGlyph1(int x, int y, int ch,
                            int r, int g, int b, int clip) = 0;         // [6] DVD; [11] RotP
    virtual void DrawGlyph1Inv(int x, int y, int ch,
                               int r, int g, int b, int clip) = 0;      // [7] DVD; [12] RotP
#endif

    // The two flushes of draw pass 0, in the order C3dView calls them.
    void Flush();                   // 00448BE2: draw and clear the queued 3D triangles (display-device.md)
    void FlushPass0();              // 00448FF5
    void FlushPass1();              // 00448F0B
    // Flush the queued triangles; blending only when `blend` is not 0.
    void FlushQueued(int blend);    // 004490DF
    void Unused449216();            // 00449216: empty, no callers

    // Distance fog for the frame.
    void ApplyFog();                // 0044AEBB
    // Fog on or off (stored in g_fogEnabled).
    void SetFog(int on);            // 00442680

    // The frame: clear (colour too when `full`), begin and end the 3D
    // scene, and show the back buffer.
    void Clear(int full);           // 00442CA2
    int  BeginScene();              // 00442D46, 0 on failure
    void EndScene();                // 00442D6C
    void Present();                 // 0044B14B
    // One line in screen pixels, ARGB colour.
    void DrawLine(int x0, int y0, int x1, int y1, DWORD colour);
    // The screenshot key. Creates the folder "screenshot" and,
    // while the key is held, saves the back buffer under the first
    // unused name through SaveScreenshot.
    void CheckScreenshotKey();

    // Text on the locked back buffer with the bitmap fonts.
    // `clip` is passed on to the
    // glyph slots. Markup such as "&r" switches the colour.
    void DrawString(int x, int y, const char* text, int clip,
                    int r, int g, int b);                  // 0044B397
    // The same with the inverted colour (255 - r, ...) and the inverted
    // glyph slot; the title screen draws it one pixel off as a shadow.
    void DrawStringInv(int x, int y, const char* text, int clip,
                       int r, int g, int b);               // 0044B6FE
    // DrawStringInv with the text's right edge at x.
    void DrawStringRight(int x, int y, const char* text, int clip,
                         int r, int g, int b);             // 0044B64B

    // Lock and unlock the back buffer for 2D drawing (bitmaps, text).
    // Lock returns 0 on failure. See App.h, g_backBufferLocked.
    int  Lock();                    // 0044AD7E; sets g_pixels / g_pitch
    void Unlock();                  // 0044B179

    // Save and restore a rectangle of the locked back buffer. `slot`
    // (0 to 3) picks one of the saved copies. The menus use them to keep
    // the field picture around the 640 x 480 menu area.
    // Both return 1.
    int  DrawStoredBattleFrame();
    int  SaveRect(int slot, int left, int top, int right, int bottom);     // 0044EB6F
    int  RestoreRect(int slot, int left, int top, int right, int bottom);  // 0044ECE1

    // Darken the whole screen: a black rectangle whose alpha
    // is `amount` (0.5 = half), after clearing the depth buffer.
    void Dim(float amount);

    // An untextured rectangle with a vertical gradient from
    // `colourTop` to `colourBottom` (ARGB, so the alpha byte makes it
    // translucent). Call inside BeginScene / EndScene.
    void FillRect(RECT* rect, DWORD colourTop, DWORD colourBottom);
    // The outline of a rectangle in one colour (ARGB).
    void DrawFrame(RECT* rect, DWORD colour);

    // One untextured triangle from the three screen vertices
    // `v`. Call inside BeginScene / EndScene.
    void FillTriangle(CScreenVertex* v);

    // Shrink the back buffer into the 220 x 180 thumbnail
    // that the next save stores. E_FAIL when the temporary surface
    // cannot be made, else 1.
    HRESULT MakeThumbnail();

    // The clip rectangle for the 2D draws.
    void SetClip(int left, int top, int right, int bottom);
    void ResetClip();

    // DrawString with the text's right edge at x; no callers.
    void DrawStringRight0(int x, int y, const char* text, int clip,
                          int r, int g, int b);

    // A textured quad over `rect`. The colour is `rgb` with
    // the alpha `alpha` (0 to 1); the texture is repeated `u` x `v`
    // times. Texture row 0 goes to rect->bottom and the last row to
    // rect->top. Call inside BeginScene / EndScene.
    void DrawTexture(RECT* rect, CTexture* tex, float alpha, DWORD rgb,
                     int u, int v);

    // Free the four SaveRect copies.
    void FreeBuckets();          // 0044ED86; suggested rename: FreeSavedRects, but changed optimized builds

    // Draw one frame of an .act sprite action at (x, y) right away.
    // `argb` is the colour (0xFFFFFFFF = unchanged), `zWrite` turns
    // depth writes on. Checks the action and frame numbers first.
    void DrawAct(int x, int y, CActRes* act, CSprRes* spr, int action,
                 int frame, float scale, int angle, DWORD argb,
                 int zWrite);       // 0044D7A7
    // A copy of DrawAct whose unturned path draws the frame
    // with the stretched frame drawer instead of DrawSprFrame.
    // Only the compass uses it.
    void DrawAct2(int x, int y, CActRes* act, CSprRes* spr, int action,
                  int frame, float scale, int angle, DWORD argb,
                  int zWrite);

    // Draw one .spr frame at (x, y), scaled and turned by
    // `angle` degrees.
    void DrawSprFrame(int x, int y, CSprFrame* frame, float scale,
                      int angle, DWORD argb, int zWrite);

    // DrawSprFrame stretched 64 pixels wider.
    void DrawSprFrameWide(int x, int y, CSprFrame* frame, float scale,
                          int angle, DWORD argb, int zWrite);
    // A palette frame on four corners (the turned path).
    void DrawSprQuad(int x0, int y0, int x1, int y1, int x2, int y2,
                     int x3, int y3, CSprFrame* frame, DWORD argb,
                     int zWrite);

    // An RGBA frame, upright or on four corners.
    void DrawRgbaFrame(int x, int y, CSprRgbaFrame* frame, float scale,
                       int angle, DWORD argb);
    void DrawRgbaQuad(int x0, int y0, int x1, int y1, int x2, int y2,
                      int x3, int y3, CSprRgbaFrame* frame, DWORD argb);

    // Draw palette frame `index` of `spr` at (x, y), scale 1,
    // with depth writes on. Shows an error for a bad index.
    void DrawSpr(int x, int y, CSprRes* spr, int index, DWORD argb);

    // The sky panorama behind the field (48 quads of `tex`).
    void DrawSky(float yaw, float pitch, CTexture* tex);   // 00449221
    // A full-screen picture, or part `part` (0-3) of one in
    // four textures; 4 = the whole screen.
    void DrawPicture(CTexture* tex, int part);
    // An unused debug panel (no callers).
    void DrawDebugBox(RECT* rc, float alpha);
    // A movie frame in `rc`, split over two textures.
    void DrawMovie(RECT* rc, IDirect3DTexture2* left, IDirect3DTexture2* right,
                   float alpha, DWORD rgb);

    // The deferred passes, in the order CArcturusView draws them. Each
    // one draws what the scene queued for it during the frame.
    void DrawShadows();             // 00445472
    void DrawWhiteModels();         // 0044354F
    void DrawDepthSprites();        // 00444412
    void DrawCutoutFaces();         // 00442D91
    void DrawRotatedQuads();        // 004460A5
    void DrawRotatedQuads2();         // 00446C32; suggested rename: DrawRgbaSprites, but changed optimized builds
    void DrawRotatedSprites();      // 004477BF
    void DrawBlended();             // 00442FFA
    void DrawTranslucentFaces();    // 00443292
    void DrawHighlights();          // 0044400D
    void DrawSortedParticles();     // 00443C33
    void DrawSortedEffects();       // 0044381D
    void DrawOverlay();             // 0044861D

    float m_projScaleX;             // +0x04 projection factors, set by
    float m_proj08;             // +0x08 00442B2A from the field of view; suggested rename: m_projScaleY, but changed optimized builds
    float m_projX;                  // +0x0C x factor (frustum side planes)
    float m_projY;                  // +0x10 y factor
    float m_aspect;                 // +0x14
    int   m_width;                  // +0x18 back buffer size in pixels
    int   m_height;                 // +0x1C
    int   m_halfWidth;              // +0x20
    int   m_halfHeight;             // +0x24
    int   m_centerX;                // +0x28 screen centre
    int   m_centerY;                // +0x2C
    int   m_frame;                  // +0x30 frame counter, ++ on Present
    int   m_fogDirty;               // +0x34 ApplyFog runs only when set
    float m_38;                     // +0x38 cleared when fog goes off
    BYTE  m_pad3C[0x48 - 0x3C];
    float m_viewPitch;              // +0x48 camera pitch, from C3dView::Draw
    float m_viewDistance;           // +0x4C camera distance, ditto
    // +0x50 the save thumbnail made by MakeThumbnail: 180 heap rows of
    // 220 pixels, bottom row first.
    std::list<WORD*> m_thumbRows;
    IDirect3DDevice3* m_device;     // +0x5C set by C3dDevice::GetRC
    // Inline, first emitted by the HUD file.
    IDirect3DDevice3* GetDevice() { return m_device; }
    IDirectDrawSurface4* m_lockSurface; // +0x60 the surface Lock locked
    // The deferred triangle queues,
    // flushed per texture in key order.
    std::map<CTexture*, std::vector<CCutoutTri> > m_cutoutTris;  // +0x64 alpha test 0xF0
    // +0x74 drawn with blend 5/6; filled with the ground's water
    // by C3dGround::Draw.
    std::map<CTexture*, std::vector<CBlendTri> > m_blendTris;   // +0x74
    // +0x84 drawn by DrawHighlights after +0xA4; no producer found. Same
    // type as +0x74: the original's CRC() constructs both with one map
    // constructor and both passes call the same begin/erase.
    std::map<CTexture*, std::vector<CBlendTri> > m_highlightTris;
    std::map<CTexture*, std::vector<CAlphaTri> > m_alphaTris;   // +0x94 translucent
    std::vector<CFlatTri*> m_flatTris;          // +0xA4 untextured, blend 2/2
    std::map<IDirect3DTexture2*, std::vector<CWhiteTri> > m_whiteTris;  // +0xB4 ZFUNC LESS
    std::map<CTexture*, std::vector<CEffectTri> > m_effectTris;   // +0xC4 depth-sorted effects
    std::map<CTexture*, std::vector<CParticleTri> > m_particleTris; // +0xD4 depth-sorted particles
    // +0xE4 constructed, never used. Only the element size is known: the
    // list's _Buynode allocates 0x28-byte nodes, so a 32-byte
    // element. CShadowPiece as that stand-in instantiates
    // allocator<CShadowPiece> early and puts vector<CShadowPiece>::_Ucopy
    // out of the DVD's emission order. CTexQuad
    // was the previous stand-in of the same size, already a CRC member
    // (m_texQuads), but China's fieldactors in-object order
    // refutes it. The original
    // type is not known; SUnk32Placeholder is a labelled unused 32-byte
    // stand-in.
    struct SUnk32Placeholder { char data[32]; };
    std::list<SUnk32Placeholder> m_listE4;
    std::vector<CDepthSprite> m_depthSprites;   // +0xF0 drawn by 00444412
    std::vector<CShadowPiece> m_shadows;        // +0x100
    std::vector<CTexQuad> m_texQuads;          // +0x110
    std::vector<CRgbaPiece> m_rgbaSprites;      // +0x120
    std::vector<CSpritePiece> m_sprites;        // +0x130
    std::vector<COverlayPiece> m_overlay;          // +0x140 drawn last, on top
    int   m_150;                    // +0x150 not used in TU 27
    // +0x154 the SaveRect copies: heap rows, bottom row first.
    std::list<WORD*> m_saved[4];
    RECT  m_clip;                   // +0x184 SetClip / ResetClip
    int   m_clipOn;                 // +0x194 1 after SetClip, 0 after ResetClip
    // (0x198 bytes in all, the size of GetRC's new)

    // Inline: queue a shadow, an
    // RGBA layer or an opaque palette layer.
    void QueueShadow(const CShadowPiece& piece) { m_shadows.push_back(piece); }
    void QueueRgbaSprite(const CRgbaPiece& piece) { m_rgbaSprites.push_back(piece); }
    void QueueSprite(const CSpritePiece& piece) { m_sprites.push_back(piece); }
    // Inline: queue an overlay
    // piece, drawn last on top.
    void QueueOverlay(const COverlayPiece& piece) { m_overlay.push_back(piece); }
    // Inline: queue a rotated textured quad.
    void QueueTexQuad(const CTexQuad& quad) { m_texQuads.push_back(quad); }

    // Inline: queue a
    // textured triangle; queue a
    // heap triangle, which the flush frees.
    void QueueCutoutTri(CTexture* tex, const CCutoutTri& tri) { m_cutoutTris[tex].push_back(tri); }
    void QueueAlphaTri(CTexture* tex, const CAlphaTri& tri) { m_alphaTris[tex].push_back(tri); }
    void QueueWhiteTri(IDirect3DTexture2* tex, const CWhiteTri& tri) { m_whiteTris[tex].push_back(tri); }
    // Inline: queue a blended
    // triangle. Defined before QueueFlatTri, which is the order the original emits them.
    void QueueBlendTri(CTexture* tex, const CBlendTri& tri) { m_blendTris[tex].push_back(tri); }
    void QueueFlatTri(CFlatTri* tri) { m_flatTris.push_back(tri); }
    // Inline: queue a depth-
    // sorted effect triangle.
    void QueueEffectTri(CTexture* tex, const CEffectTri& tri) { m_effectTris[tex].push_back(tri); }
    // Inline: queue a depth-
    // sorted particle triangle.
    void QueueParticleTri(CTexture* tex, const CParticleTri& tri) { m_particleTris[tex].push_back(tri); }

    // Inline: queue a piece for the depth-written sprite pass.
    void QueueDepthSprite(const CDepthSprite& piece)
    {
        m_depthSprites.push_back(piece);
    }
};

// The mesh renderer: queue one animated .rsm node tree, moved by
// `world`, for the current frame. A free __fastcall function: rc goes in
// ecx and world in edx. dx/dy shift the result on screen and sx/sy
// scale it. `color` is the vertex colour (-1 = unchanged); the 3D
// enemies pass their m_68 countdown, a blink value (-1, 0, 1) and a
// flash mode in the three unknowns (battle_base.cpp), which are not
// traced further.
void __fastcall DrawAnimNode(CRC* rc, const CMatrix& world, int frame,
                             C3dAnimNode* node, int translucent, int color,
                             int unknown1, int unknown2, int unknown3,
                             int dx, int dy, float sx, float sy);   // 00472A95

// The double-byte glyph index (lead - 0x81) * 0xBE + trail -
// 0x40, with no range check. An inline that /Ob0
// leaves out of line.
inline int __fastcall SjisGlyph(BYTE lead, BYTE trail)
{
#if defined(ARC_RELEASE_CHINA)
    // China uses 0xBF per lead.
    return (lead - 0x81) * 0xBF + trail - 0x40;
#else
    return (lead - 0x81) * 0xBE + trail - 0x40;
#endif
}

#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
// RotP: KS X 1001 94-trail
// index, lead 0xB0 for Hangul (bound 0x92E) and 0xCA for Hanja
// (bound 0x1318).
inline int __fastcall KsGlyphHangul(BYTE lead, BYTE trail)
{
    return (lead - 0xB0) * 0x5E + trail - 0xA1;
}
inline int __fastcall KsGlyphHanja(BYTE lead, BYTE trail)
{
    return (lead - 0xCA) * 0x5E + trail - 0xA1;
}
#endif

// The width in pixels of `text` in the DrawString font: 15
// for a double-byte character, the width table for a single
// byte, nothing for "&" and the colour letter after it. A free
// __fastcall function (text in ecx).
int __fastcall GetStringWidth(const char* text);

// Draw the animated mouse cursor at (x, y).
// A free __fastcall function: rc goes in ecx and x in edx.
void __fastcall DrawCursor(CRC* rc, int x, int y);

// Draw another of the animated cursors of system\cursors.act
// at (x, y). __fastcall like
// DrawCursor.
void __fastcall DrawCursorAct8(CRC* rc, int x, int y);

// The turning "more" mark of the message window at (x, y).
// __fastcall like DrawCursor.
void __fastcall DrawMoreMark(CRC* rc, int x, int y);

// The generic dialog frame, a nine-slice from
// system\dlgFrame. x and y are pixels; width and
// height are in 20-pixel cells. A free __fastcall function.
void __fastcall DrawDialogFrame(CRC* rc, int x, int y, int width, int height,
                                int style, DWORD colour, int zWrite);

// The locked back buffer and its pitch in pixels.
extern WORD* g_pixels;
extern int   g_pitch;

// The single-byte advance widths; the
// double-byte and single-byte glyph bitmaps.
extern int  g_charWidths[128];
#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
extern BYTE g_glyphsHanja[0x182A60];
extern BYTE g_glyphsArcfont[0xB9E38];
extern BYTE g_glyphsJamo[0x75B4];
#elif defined(ARC_RELEASE_CHINA)
extern BYTE g_glyphs2[0x76FA88];     // China (display.cpp)
#else
extern BYTE g_glyphs2[0x76FA88];
extern BYTE g_glyphsHanja[0x182A60];
extern BYTE g_glyphsArcfont[0xB9E38];
extern BYTE g_glyphsJamo[0x75B4];
#endif
extern BYTE g_glyphs1[0x8700];

// The fog mode, first of the six fog dwords the save stores
// as one block.
extern int g_fogMode;

// The fog switch that SetFog writes.
extern int g_fogEnabled;

// The fog colour (0xFFFFFFFF from the constructor); also the
// colour argument of C3dDevice::ClearZBuffer.
extern DWORD g_fogColor;

// The fog density (0.33 from the
// constructor), start and end as fractions of the view range;
// `setfog` writes all three.
extern float g_fogDensity;
extern float g_fogStart;
extern float g_fogEnd;

// The two concrete renderers, one per 16-bit pixel format. Their
// constructors are the compiler-made ones: the base
// constructor, then the vtable.
class CRC565 : public CRC                   // vtable 0063B28C
{
public:
    virtual int  SaveScreenshot(const char* path);
    virtual void DrawBitmap(int x, int y, CBitmapRes* bmp, int scale);
    virtual void DrawOpacityBitmap(int x, int y, CBitmapRes* bmp,
                                   DWORD rgb, int scale);
    virtual int  SaveThumbnail(const char* path);
    virtual void DrawThumbnail(int x, int y, const char* path);
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses the glyph slot order described on CRC.
    virtual void DrawGlyphJamo(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangul(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHanja(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip);
    virtual void DrawGlyphJamoInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangulInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHanjaInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip);
#else
#if defined(ARC_RELEASE_ROTP)
    virtual void DrawGlyphJamo(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangul(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHanja(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphJamoInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangulInv(int x, int y, int glyph, int r, int g, int b, int clip);
#endif
    virtual void DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip);
    virtual void DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip);
#endif
};

class CRC555 : public CRC                   // vtable 0063B2B0
{
public:
    virtual int  SaveScreenshot(const char* path);
    virtual void DrawBitmap(int x, int y, CBitmapRes* bmp, int scale);
    virtual void DrawOpacityBitmap(int x, int y, CBitmapRes* bmp,
                                   DWORD rgb, int scale);
    virtual int  SaveThumbnail(const char* path);
    virtual void DrawThumbnail(int x, int y, const char* path);
#if defined(ARC_FAMILY_2001)
    // The 2001 family uses the glyph slot order described on CRC.
    virtual void DrawGlyphJamo(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangul(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHanja(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip);
    virtual void DrawGlyphJamoInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangulInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHanjaInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip);
#else
#if defined(ARC_RELEASE_ROTP)
    virtual void DrawGlyphJamo(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangul(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHanja(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphJamoInv(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyphHangulInv(int x, int y, int glyph, int r, int g, int b, int clip);
#endif
    virtual void DrawGlyph2(int x, int y, int glyph, int r, int g, int b, int clip);
    virtual void DrawGlyph1(int x, int y, int ch, int r, int g, int b, int clip);
    virtual void DrawGlyph1Inv(int x, int y, int ch, int r, int g, int b, int clip);
#endif
};

#endif // ARC_RC_H
