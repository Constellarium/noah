// c3dfieldmodel.cpp - the model actors: C3dFieldModel ("3dmodel", a map
// object that shows an animated .rsx model), C3dFieldEnemy ("3denemy", a
// model that chases the player and starts a battle on touch) and
// CMacroActor3d ("macroactor3d", the cutscene copy of C3dFieldModel on
// top of CMacroActor), together with the mesh renderer they draw with.

#include "Common.h"
#include <math.h>
#include <stdlib.h>
#include "3dFieldModel.h"
#include "AnimModel.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Ground.h"
#include "Attr.h"
#include "Player.h"
#include "RC.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "Texture.h"
#include "App.h"

// The work buffers of the mesh renderer: the frame's vertices after the
// distortion, and their projections.
// Declared in reverse of the original's .bss order (precompiled header).
static CScreenVertex s_screen[1000];   // 00E068D8
static CVector s_verts[1000];          // 00E039F8

static const float PI = 3.141592f;

// Inline: sin x during one sixth of every 6 pi cycle
// of x, 0 for the rest.
inline double __stdcall Burst(double x)
{
    float f = x / (6.0f * PI);
    f -= (int)f;
    if (f >= 1.0f / 6.0f || f <= -1.0f / 6.0f)
        return 0.0;
    return sin(x);
}

// The rsxeffect wobble. Scales the vertex's x and z by a wave
// of the game timer and its height, and returns a texture offset in u
// and w.
void __fastcall Distort(CVector* v, int mode, float* u, float* w)
{
    int* t = &g_gameFrame->m_game.m_stateTime;
    CVector* p = v;
    switch (mode) {
    case 1: {
        float scale = (sin(p->y * 0.5f + *t / 6.0f) * (abs((int)(p->y / 55.0f)) + 1.0f) + 23.0) / 23.0;
        p->x = scale * p->x;
        p->z = scale * p->z;
        int d = abs(*t / 3 % 120);
        *u = d / 240.0f;
        *w = d / 240.0f;
        break;
    }
    case 2: {
        float scale = (Burst(p->y * 0.23f + *t / 5.5f) * 2.3f + 23.0) / 23.0;
        p->x = scale * p->x;
        p->z = scale * p->z;
        int d = abs(*t / 3 % 120);
        *u = d / 240.0f;
        *w = d / 240.0f;
        break;
    }
    }
}

// The mesh renderer: project the node's vertices for `frame`, then queue
// each face that faces the camera (or is two-sided, wound the other way)
// on its texture, with an optional untextured copy (unknown1). With a
// distortion mode (unknown3) the vertices wobble and the texture scrolls,
// except on the two line/flash textures. The scroll offset of v reads du,
// not dv; Distort always sets the two alike, so nothing shows.
void __fastcall DrawAnimNode(CRC* rc, const CMatrix& world, int frame,
                             C3dAnimNode* node, int translucent, int color,
                             int unknown1, int unknown2, int unknown3,
                             int dx, int dy, float sx, float sy)
{
    CVector tv;
    CVector v;
    float uOff = 0;
    float vAdd = 0;
    float du = 0;
    float vv = 0;
    if (node->m_vertCount > 1000) {
        ShowError("node->m_numVertices > MAX_VERTEX_PER_MESH");
        return;
    }
    int i;
    float oow;
    for (i = 0; i < node->m_vertCount; i++) {
        v = node->m_frames[frame].m_verts[i];
        if (unknown3)
            Distort(&v, unknown3, &du, &vv);
        tv.Transform(v, world);
        if (tv.z < CLIP_NEAR)
            tv.z = CLIP_NEAR;
        oow = 1.0f / tv.z;
        s_screen[i].sx = tv.x * oow * rc->m_projScaleX * sx + rc->m_centerX + unknown2 + dx;
        s_screen[i].sy = tv.y * oow * rc->m_proj08 * sy + rc->m_centerY + dy;
        s_screen[i].sz = oow;
    }
    if (!node->m_texCount) {
        // no textures: only the children are drawn (an empty block in
        // the original, which leaves a jump over the else)
    } else {
        for (i = 0; i < node->m_faceCount; i++) {
            CFace* face = &node->m_faces[i];
            int idx0 = face->vertex[0];
            int idx1 = face->vertex[1];
            int idx2 = face->vertex[2];
            CScreenVertex* sp0 = &s_screen[idx0];
            CScreenVertex* sp1 = &s_screen[idx1];
            CScreenVertex* sp2 = &s_screen[idx2];
            bool front = (sp1->sx - sp0->sx) * (sp2->sy - sp0->sy)
                         < (sp2->sx - sp0->sx) * (sp1->sy - sp0->sy);
            int frm = frame;
            if (node->m_sharedTexVerts)
                frm = 0;
            if (unknown3) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                if (node->m_textures[face->texture]->m_name == "\xc4\xb3\xb8\xaf\xc5\xcd\\line-07.bmp"
                    || node->m_textures[face->texture]->m_name == "\xc4\xb3\xb8\xaf\xc5\xcd\\chang-001.bmp") {
#else
                if (node->m_textures[face->texture]->m_name == "charic\\line-07.bmp"
                    || node->m_textures[face->texture]->m_name == "charic\\chang-001.bmp") {
#endif
                    uOff = 0;
                    vAdd = 0;
                } else {
                    uOff = du;
                    vAdd = du;
                }
            }
            if (front) {
                if (!translucent) {
                    CCutoutTri tri;
                    tri.v[0].sx = sp0->sx;
                    tri.v[0].sy = sp0->sy;
                    tri.v[0].rhw = sp0->sz;
                    tri.v[0].color = node->m_colors[i].c[0] | 0xFF000000;
                    tri.v[0].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[0]].u;
                    tri.v[0].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[0]].v;
                    tri.v[1].sx = sp1->sx;
                    tri.v[1].sy = sp1->sy;
                    tri.v[1].rhw = sp1->sz;
                    tri.v[1].color = node->m_colors[i].c[1] | 0xFF000000;
                    tri.v[1].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[1]].u;
                    tri.v[1].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[1]].v;
                    tri.v[2].sx = sp2->sx;
                    tri.v[2].sy = sp2->sy;
                    tri.v[2].rhw = sp2->sz;
                    tri.v[2].color = node->m_colors[i].c[2] | 0xFF000000;
                    tri.v[2].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[2]].u;
                    tri.v[2].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[2]].v;
                    if (unknown3) {
                        // BUG-MODEL-003: wrap all three vertices (tri.v[k]), not only vertex 0.
                        for (int k = 0; k < 3; k++) {
                            if (tri.v[k].tu > 1.0f)
                                tri.v[k].tu -= 1.0f;
                            if (tri.v[k].tv > 1.0f)
                                tri.v[k].tv -= 1.0f;
                        }
                    }
                    rc->QueueCutoutTri(node->m_textures[face->texture], tri);
                } else if ((color & 0xFFFFFF) == 0) {
                    CAlphaTri tri;
                    tri.v[0].sx = sp0->sx;
                    tri.v[0].sy = sp0->sy;
                    tri.v[0].rhw = sp0->sz;
                    tri.v[0].color = (node->m_colors[i].c[0] & 0xFFFFFF) + color;
                    tri.v[0].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[0]].u;
                    tri.v[0].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[0]].v;
                    tri.v[1].sx = sp1->sx;
                    tri.v[1].sy = sp1->sy;
                    tri.v[1].rhw = sp1->sz;
                    tri.v[1].color = (node->m_colors[i].c[1] & 0xFFFFFF) + color;
                    tri.v[1].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[1]].u;
                    tri.v[1].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[1]].v;
                    tri.v[2].sx = sp2->sx;
                    tri.v[2].sy = sp2->sy;
                    tri.v[2].rhw = sp2->sz;
                    tri.v[2].color = (node->m_colors[i].c[2] & 0xFFFFFF) + color;
                    tri.v[2].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[2]].u;
                    tri.v[2].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[2]].v;
                    if (unknown3) {
                        // BUG-MODEL-003: wrap all three vertices (tri.v[k]), not only vertex 0.
                        for (int k = 0; k < 3; k++) {
                            if (tri.v[k].tu > 1.0f)
                                tri.v[k].tu -= 1.0f;
                            if (tri.v[k].tv > 1.0f)
                                tri.v[k].tv -= 1.0f;
                        }
                    }
                    rc->QueueAlphaTri(node->m_textures[face->texture], tri);
                } else {
                    CAlphaTri tri;
                    tri.v[0].sx = sp0->sx;
                    tri.v[0].sy = sp0->sy;
                    tri.v[0].rhw = sp0->sz;
                    tri.v[0].color = node->m_colors[i].c[0] & color;
                    tri.v[0].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[0]].u;
                    tri.v[0].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[0]].v;
                    tri.v[1].sx = sp1->sx;
                    tri.v[1].sy = sp1->sy;
                    tri.v[1].rhw = sp1->sz;
                    tri.v[1].color = node->m_colors[i].c[1] & color;
                    tri.v[1].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[1]].u;
                    tri.v[1].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[1]].v;
                    tri.v[2].sx = sp2->sx;
                    tri.v[2].sy = sp2->sy;
                    tri.v[2].rhw = sp2->sz;
                    tri.v[2].color = node->m_colors[i].c[2] & color;
                    tri.v[2].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[2]].u;
                    tri.v[2].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[2]].v;
                    if (unknown3) {
                        // BUG-MODEL-003: wrap all three vertices (tri.v[k]), not only vertex 0.
                        for (int k = 0; k < 3; k++) {
                            if (tri.v[k].tu > 1.0f)
                                tri.v[k].tu -= 1.0f;
                            if (tri.v[k].tv > 1.0f)
                                tri.v[k].tv -= 1.0f;
                        }
                    }
                    rc->QueueAlphaTri(node->m_textures[face->texture], tri);
                }
                if (unknown1) {
                    CFlatTri* flat = new CFlatTri;
                    flat->v[0].sx = sp0->sx;
                    flat->v[0].sy = sp0->sy;
                    flat->v[0].rhw = sp0->sz;
                    flat->v[0].color = color;
                    flat->v[1].sx = sp1->sx;
                    flat->v[1].sy = sp1->sy;
                    flat->v[1].rhw = sp1->sz;
                    flat->v[1].color = color;
                    flat->v[2].sx = sp2->sx;
                    flat->v[2].sy = sp2->sy;
                    flat->v[2].rhw = sp2->sz;
                    flat->v[2].color = color;
                    rc->QueueFlatTri(flat);
                }
            } else if (face->twoSided) {
                if (!translucent) {
                    CCutoutTri tri;
                    tri.v[0].sx = sp0->sx;
                    tri.v[0].sy = sp0->sy;
                    tri.v[0].rhw = sp0->sz;
                    tri.v[0].color = node->m_colors[i].c[0] | 0xFF000000;
                    tri.v[0].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[0]].u;
                    tri.v[0].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[0]].v;
                    tri.v[2].sx = sp1->sx;
                    tri.v[2].sy = sp1->sy;
                    tri.v[2].rhw = sp1->sz;
                    tri.v[2].color = node->m_colors[i].c[1] | 0xFF000000;
                    tri.v[2].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[1]].u;
                    tri.v[2].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[1]].v;
                    tri.v[1].sx = sp2->sx;
                    tri.v[1].sy = sp2->sy;
                    tri.v[1].rhw = sp2->sz;
                    tri.v[1].color = node->m_colors[i].c[2] | 0xFF000000;
                    tri.v[1].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[2]].u;
                    tri.v[1].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[2]].v;
                    if (unknown3) {
                        // BUG-MODEL-003: wrap all three vertices (tri.v[k]), not only vertex 0.
                        for (int k = 0; k < 3; k++) {
                            if (tri.v[k].tu > 1.0f)
                                tri.v[k].tu -= 1.0f;
                            if (tri.v[k].tv > 1.0f)
                                tri.v[k].tv -= 1.0f;
                        }
                    }
                    rc->QueueCutoutTri(node->m_textures[face->texture], tri);
                } else if ((color & 0xFFFFFF) == 0) {
                    CAlphaTri tri;
                    tri.v[0].sx = sp0->sx;
                    tri.v[0].sy = sp0->sy;
                    tri.v[0].rhw = sp0->sz;
                    tri.v[0].color = (node->m_colors[i].c[0] & 0xFFFFFF) + color;
                    tri.v[0].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[0]].u;
                    tri.v[0].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[0]].v;
                    tri.v[2].sx = sp1->sx;
                    tri.v[2].sy = sp1->sy;
                    tri.v[2].rhw = sp1->sz;
                    tri.v[2].color = (node->m_colors[i].c[1] & 0xFFFFFF) + color;
                    tri.v[2].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[1]].u;
                    tri.v[2].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[1]].v;
                    tri.v[1].sx = sp2->sx;
                    tri.v[1].sy = sp2->sy;
                    tri.v[1].rhw = sp2->sz;
                    tri.v[1].color = (node->m_colors[i].c[2] & 0xFFFFFF) + color;
                    tri.v[1].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[2]].u;
                    tri.v[1].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[2]].v;
                    if (unknown3) {
                        // BUG-MODEL-003: wrap all three vertices (tri.v[k]), not only vertex 0.
                        for (int k = 0; k < 3; k++) {
                            if (tri.v[k].tu > 1.0f)
                                tri.v[k].tu -= 1.0f;
                            if (tri.v[k].tv > 1.0f)
                                tri.v[k].tv -= 1.0f;
                        }
                    }
                    rc->QueueAlphaTri(node->m_textures[face->texture], tri);
                } else {
                    CAlphaTri tri;
                    tri.v[0].sx = sp0->sx;
                    tri.v[0].sy = sp0->sy;
                    tri.v[0].rhw = sp0->sz;
                    tri.v[0].color = node->m_colors[i].c[0] & color;
                    tri.v[0].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[0]].u;
                    tri.v[0].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[0]].v;
                    tri.v[2].sx = sp1->sx;
                    tri.v[2].sy = sp1->sy;
                    tri.v[2].rhw = sp1->sz;
                    tri.v[2].color = node->m_colors[i].c[1] & color;
                    tri.v[2].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[1]].u;
                    tri.v[2].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[1]].v;
                    tri.v[1].sx = sp2->sx;
                    tri.v[1].sy = sp2->sy;
                    tri.v[1].rhw = sp2->sz;
                    tri.v[1].color = node->m_colors[i].c[2] & color;
                    tri.v[1].tu = uOff + node->m_frames[frm].m_texVerts[face->texVertex[2]].u;
                    tri.v[1].tv = vAdd + node->m_frames[frm].m_texVerts[face->texVertex[2]].v;
                    if (unknown3) {
                        // BUG-MODEL-003: wrap all three vertices (tri.v[k]), not only vertex 0.
                        for (int k = 0; k < 3; k++) {
                            if (tri.v[k].tu > 1.0f)
                                tri.v[k].tu -= 1.0f;
                            if (tri.v[k].tv > 1.0f)
                                tri.v[k].tv -= 1.0f;
                        }
                    }
                    rc->QueueAlphaTri(node->m_textures[face->texture], tri);
                }
                if (unknown1) {
                    CFlatTri* flat = new CFlatTri;
                    flat->v[0].sx = sp0->sx;
                    flat->v[0].sy = sp0->sy;
                    flat->v[0].rhw = sp0->sz;
                    flat->v[0].color = color;
                    flat->v[2].sx = sp1->sx;
                    flat->v[2].sy = sp1->sy;
                    flat->v[2].rhw = sp1->sz;
                    flat->v[2].color = color;
                    flat->v[1].sx = sp2->sx;
                    flat->v[1].sy = sp2->sy;
                    flat->v[1].rhw = sp2->sz;
                    flat->v[1].color = color;
                    rc->QueueFlatTri(flat);
                }
            }
        }
    }
    std::list<C3dAnimNode*>::iterator it = node->m_children.begin();
    while (it != node->m_children.end()) {
        DrawAnimNode(rc, world, frame, *it, translucent, color, unknown1,
                     unknown2, unknown3, dx, dy, sx, sy);
        it++;
    }
}

void __fastcall DrawFlatMesh(CRC* rc, C3dAnimNode* node, DWORD color);

// No callers: a node tree laid flat on the ground under `pos`
// (a shadow). Each vertex is projected with `model`, scaled to a
// 640 x 480 screen and used as an x/z offset from pos; the height map
// gives its y. The flattened copy is then projected with `view` and
// queued untextured-white by DrawFlatMesh.
void __fastcall DrawFlatNode(CRC* rc, const CMatrix& view, const CMatrix& model,
                             int frame, C3dAnimNode* node, DWORD color,
                             CVector pos, int dx)
{
    CVector tv;
    CArcturusFrame* gf = g_gameFrame;
    if (node->m_vertCount > 1000) {
        ShowError("node->m_numVertices > MAX_VERTEX_PER_MESH");
        return;
    }
    int i;
    float oow;
    for (i = 0; i < node->m_vertCount; i++) {
        float y = node->m_frames[frame].m_verts[i].y;
        tv.Transform(node->m_frames[frame].m_verts[i], model);
        if (tv.z < CLIP_NEAR)
            tv.z = CLIP_NEAR;
        oow = 1.0f / tv.z;
        s_verts[i].x = -tv.x * oow * rc->m_projScaleX * 640.0f / rc->m_width;
        s_verts[i].z = tv.y * oow * rc->m_proj08 * 480.0f / rc->m_height;
        s_verts[i].y = gf->GetWorld()->m_attr->GetHeight(pos.x + s_verts[i].x,
                                                         pos.z + s_verts[i].z);
    }
    for (i = 0; i < node->m_vertCount; i++) {
        tv.Transform(s_verts[i], view);
        if (tv.z < CLIP_NEAR)
            tv.z = CLIP_NEAR;
        oow = 1.0f / tv.z;
        s_screen[i].sx = tv.x * oow * rc->m_projScaleX + rc->m_centerX + dx;
        s_screen[i].sy = tv.y * oow * rc->m_proj08 + rc->m_centerY;
        s_screen[i].sz = oow;
    }
    DrawFlatMesh(rc, node, color);
    std::list<C3dAnimNode*>::iterator it = node->m_children.begin();
    while (it != node->m_children.end()) {
        DrawFlatNode(rc, view, model, frame, *it, color, pos, dx);
        it++;
    }
}

// Only called by DrawFlatNode: queue the projected faces of
// `node` with white.bmp in `color`, lifted a little towards the camera.
void __fastcall DrawFlatMesh(CRC* rc, C3dAnimNode* node, DWORD color)
{
    float bias = 0.00002f;
    CTexture* white = g_textures.GetOrLoad("white.bmp", 0);
    CVector pt;     // never used
    int idx;
    for (idx = 0; idx < node->m_faceCount; idx++) {
        CFace* face = &node->m_faces[idx];
        int idx0 = face->vertex[0];
        int idx1 = face->vertex[1];
        int idx2 = face->vertex[2];
        CScreenVertex* sp0 = &s_screen[idx0];
        CScreenVertex* sp1 = &s_screen[idx1];
        CScreenVertex* sp2 = &s_screen[idx2];
        bool front = (sp1->sx - sp0->sx) * (sp2->sy - sp0->sy)
                     < (sp2->sx - sp0->sx) * (sp1->sy - sp0->sy);
        if (front) {
                CWhiteTri tri;
                tri.v[0].sx = sp0->sx;
                tri.v[0].sy = sp0->sy;
                tri.v[0].rhw = bias + sp0->sz;
                tri.v[0].color = color;
                tri.v[0].tu = 0;
                tri.v[0].tv = 0;
                tri.v[1].sx = sp1->sx;
                tri.v[1].sy = sp1->sy;
                tri.v[1].rhw = bias + sp1->sz;
                tri.v[1].color = color;
                tri.v[1].tu = 0;
                tri.v[1].tv = 1.0f;
                tri.v[2].sx = sp2->sx;
                tri.v[2].sy = sp2->sy;
                tri.v[2].rhw = bias + sp2->sz;
                tri.v[2].color = color;
                tri.v[2].tu = 1.0f;
                // BUG-MODEL-005: index 3 is past the end; v[2].tv stays unset.
                tri.v[2].tv = 1.0f;
                rc->QueueWhiteTri(white->GetTexture(), tri);
        } else if (face->twoSided) {
                CWhiteTri tri;
                tri.v[0].sx = sp0->sx;
                tri.v[0].sy = sp0->sy;
                tri.v[0].rhw = bias + sp0->sz;
                tri.v[0].color = color;
                tri.v[0].tu = 0;
                tri.v[0].tv = 0;
                tri.v[2].sx = sp1->sx;
                tri.v[2].sy = sp1->sy;
                tri.v[2].rhw = bias + sp1->sz;
                tri.v[2].color = color;
                tri.v[2].tu = 0;
                tri.v[2].tv = 1.0f;
                tri.v[1].sx = sp2->sx;
                tri.v[1].sy = sp2->sy;
                tri.v[1].rhw = bias + sp2->sz;
                tri.v[1].color = color;
                tri.v[1].tu = 1.0f;
                tri.v[1].tv = 1.0f;
                rc->QueueWhiteTri(white->GetTexture(), tri);
        }
    }
}

IMPLEMENT_FACTORY_NAMED(C3dFieldModel, "3dmodel")

C3dFieldModel::C3dFieldModel()
{
    m_modelFrame = 0;
    m_curAction = -1;
    m_actionSpeed = 1;
    m_is3d = 1;
    m_rotateForever = 0;
    m_playing = 1;
    m_repeat = 0;
    m_rot.Set(0.0f, 0.0f, 0.0f);
    m_gravityOn = 0;
    m_gravity = 1.0f;
    m_spring = 1.0f;
    m_friction = 1.0f;
    m_rsxEffect = 0;
    m_effectToggle = 0;
    m_alphaOpaque = 0xFF;
    m_94 = 0;
    SetState(0);
}

C3dFieldModel::~C3dFieldModel()
{
    m_actions.erase(m_actions.begin(), m_actions.end());
}

void C3dFieldModel::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;

    float scl = m_model->m_scale;
    CVector offs = m_model->m_offset;
    CMatrix matrix;
    matrix.SetScale(scl, scl, scl);
    matrix.Translate(offs);
    matrix.RotateY(DegToRad(m_rot.y));
    matrix.RotateX(DegToRad(m_rot.x));
    matrix.RotateZ(DegToRad(m_rot.z));
    matrix.Translate(m_pos);
    CMatrix world;
    world.Multiply(matrix, *view);

    // The light is baked into the face colours once per model resource.
    if (!m_model->m_lit) {
        CVector lightDir;
        CVector color;
        CVector ambient;
        lightDir.Set(1.0f, 1.0f, 0.0f);
        lightDir.Normalize();
        color.Set(1.0f, 1.0f, 1.0f);
        ambient.Set(0.45f, 0.45f, 0.45f);
        int shade = m_model->m_shadeType;
        int modelAlpha = m_model->m_alpha;
        m_model->GetRoot()->Light(world, m_modelFrame, lightDir, color, ambient, shade, modelAlpha);
        m_model->m_lit = 1;
    }

    int alpha = 0;
    int diffuse = 0xFFFFFFFF;
    if (m_model->m_alpha != 0xFF)
        alpha = 1;
    if (m_rsxEffect == 1 || m_rsxEffect == 2) {
        m_effectToggle = 1 - m_effectToggle;
        if (m_effectToggle) {
            alpha = 0;
            if (m_alphaOpaque != 0xFF) {
                alpha = 1;
                diffuse = m_alphaOpaque << 24;
            }
        }
    }
    DrawAnimNode(rc, world, m_modelFrame, m_model->GetRoot(), alpha, diffuse,
                 0, 0, m_rsxEffect, 0, 0, 1.0f, 1.0f);

    if (m_94) {
        // The sprite shadow of CBattleObject::DrawShadow without the tint.
        // Bug: the point goes through the model matrix, not
        // the view.
        CShadowPiece p;
        float scale = 1.0f;
        CVector sFeet;
        CVector shadowGround = m_pos;
        CActRes* act;
        float x1;
        float shadowInv;
        CActLayer* shadowLayer;
        CScreenVertex vt;      // only the first two floats are written; the name only places it in the /Od frame
        float shadowRatio;
        CSprRes* fSpr;
        float sY1;
        float scrX0;
        float sY0;
        int col;

        shadowGround.y = m_groundY - 0.05f;
        sFeet.Transform(shadowGround, matrix);
        if (sFeet.z < CLIP_NEAR + 2.0f)
            sFeet.z = CLIP_NEAR + 2.0f;
        shadowInv = 1.0f / (sFeet.z - 2.0f);
        vt.sx = sFeet.x * shadowInv * rc->m_projScaleX + rc->m_centerX;
        vt.sy = sFeet.y * shadowInv * rc->m_proj08 + rc->m_centerY;
        shadowRatio = shadowInv * rc->m_projScaleX / 7.0f;

        fSpr = (CSprRes*)GetResMgr()->Get("shadow.spr");
        act = (CActRes*)GetResMgr()->Get("shadow.act");
        shadowLayer = act->GetFrame(0, 0)->m_layers[0];
        col = (shadowLayer->a << 24) + (shadowLayer->r << 16) + (shadowLayer->g << 8) + shadowLayer->b;

        scrX0 = shadowLayer->x * shadowRatio * scale;
        x1 = (shadowLayer->x + fSpr->m_frames[0]->m_width) * shadowRatio * scale;
        sY1 = (shadowLayer->y + fSpr->m_frames[0]->m_height) * shadowRatio * scale;
        sY0 = shadowLayer->y * shadowRatio * scale;
        if (vt.sy + sY0 >= rc->m_height || vt.sy + sY1 <= 0.0f || vt.sx - x1 >= rc->m_width || vt.sx - scrX0 <= 0.0f)
            return;

        p.top = vt.sy + sY0;
        p.bottom = vt.sy + sY1;
        p.left = vt.sx - scrX0;
        p.right = vt.sx - x1;
        p.rhwBottom = shadowInv;
        p.rhwTop = shadowInv;
        p.frame = fSpr->m_frames[0];
        p.colour = col;
        rc->QueueShadow(p);
    }
}

bool C3dFieldModel::Update()
{
    Animate();
    RotateStep();
    if (m_gravityOn == 1 && m_state != 0x11) {
        CVector old = m_pos;
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
        if (GetFrame()->GetWorld()->TestPoint(m_pos) == 3)
            m_pos = old;
        m_vel += m_accel;
        ApplyGravity(m_gravity);
        if (m_inAir == 0) {
            if (m_vel.y > 0.5) {
                m_vel.y = m_vel.y / -2.0f * m_spring;
                m_inAir = 1;
            }
            m_vel.x = m_vel.x / (1.5f * m_friction);
            m_vel.z = m_vel.z / (1.5f * m_friction);
        }
    }
    StateStep(m_state);
    m_groundY = GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z);
    return true;
}

void C3dFieldModel::Animate()
{
    if (!m_playing)
        return;
    m_tick++;
    if (m_tick % m_actionSpeed == 0)
        m_modelFrame++;
    if (m_curAction == -1) {
        m_modelFrame = 0;
        return;
    }
    if (m_modelFrame > m_actions[m_curAction].second) {
        if (m_repeat == 0) {
            m_modelFrame = m_actions[m_curAction].second;
            m_playing = 0;
        } else {
            m_modelFrame = m_actions[m_curAction].first;
        }
    }
}

void C3dFieldModel::RotateStep()
{
    if (m_rotateForever) {
        m_rot.x += m_rotSpeed.x;
        m_rot.y += m_rotSpeed.y;
        m_rot.z += m_rotSpeed.z;
        if (m_rot.x > 359.0f) m_rot.x -= 360.0f;
        if (m_rot.x < 0.0f) m_rot.x += 360.0f;
        if (m_rot.y > 359.0f) m_rot.y -= 360.0f;
        if (m_rot.y < 0.0f) m_rot.y += 360.0f;
        if (m_rot.z > 359.0f) m_rot.z -= 360.0f;
        if (m_rot.z < 0.0f) m_rot.z += 360.0f;
    } else {
        if (m_rot.x != m_targetRot.x) {
            if (abs((int)(m_rot.x - m_targetRot.x)) <= abs((int)m_rotSpeed.x))
                m_rot.x = m_targetRot.x;
            else
                m_rot.x += m_rotSpeed.x;
            if (m_rot.x > 359.0f) m_rot.x -= 360.0f;
            if (m_rot.x < 0.0f) m_rot.x += 360.0f;
        }
        if (m_rot.y != m_targetRot.y) {
            if (abs((int)(m_rot.y - m_targetRot.y)) <= abs((int)m_rotSpeed.y))
                m_rot.y = m_targetRot.y;
            else
                m_rot.y += m_rotSpeed.y;
            if (m_rot.y > 359.0f) m_rot.y -= 360.0f;
            if (m_rot.y < 0.0f) m_rot.y += 360.0f;
        }
        if (m_rot.z != m_targetRot.z) {
            if (abs((int)(m_rot.z - m_targetRot.z)) <= abs((int)m_rotSpeed.z))
                m_rot.z = m_targetRot.z;
            else
                m_rot.z += m_rotSpeed.z;
            if (m_rot.z > 359.0f) m_rot.z -= 360.0f;
            if (m_rot.z < 0.0f) m_rot.z += 360.0f;
        }
    }
}

int C3dFieldModel::StateStep(int state)
{
    switch (state) {
    case 0x11: {
        // moveaccel: fly until the target point starts to get farther.
        float before = Distance3d(m_target.x, m_target.y, m_target.z);
        m_pos += m_vel;
        m_vel += m_accel;
        if (Distance3d(m_target.x, m_target.y, m_target.z) > before)
            SetState(0);
        break;
    }
    }
    return 1;
}

void C3dFieldModel::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0xB:
        m_targetRot = m_rot;
        m_rotSpeed.Set(1.0f, 1.0f, 1.0f);
        SetState(0);
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    case 0x34:
        m_gravityOn = 1;
        break;
    case 0x35:
        m_gravityOn = 0;
        break;
    case 0x36: {
        float* f = (float*)a;
        m_gravity = *f;
        break;
    }
    case 0x38: {
        float* f = (float*)a;
        m_spring = *f;
        break;
    }
    case 0x39: {
        float* f = (float*)a;
        m_friction = *f;
        break;
    }
    case 0x3A:
        m_rsxEffect = a;
        break;
    case 0x3B:
        if (a < 0 || a > 255)
            ShowError("Invalid Range");
        m_alphaOpaque = a;
        break;
    case 0x37: {
        float* v = (float*)a;
        m_vel = CVector(v[0], v[1], v[2]);
        break;
    }
    case 0x22: {
        float* v = (float*)a;
        m_vel = VectorTo(CVector(v[0], v[1], v[2]), v[3]);
        m_accel = VectorTo(CVector(v[0], v[1], v[2]), v[4]);
        m_target = CVector(v[0], v[1], v[2]);
        SetState(0x11);
        break;
    }
    case 0x23: {
        float* x = (float*)a;
        float* y = (float*)b;
        float* z = (float*)c;
        m_rot.x = *x;
        m_rot.y = *y;
        m_rot.z = *z;
        m_targetRot = m_rot;
        break;
    }
    case 0x24: {
        float* x = (float*)a;
        float* y = (float*)b;
        float* z = (float*)c;
        m_rotSpeed.x = *x;
        m_rotSpeed.y = *y;
        m_rotSpeed.z = *z;
        break;
    }
    case 0x25: {
        float* x = (float*)a;
        float* y = (float*)b;
        float* z = (float*)c;
        m_targetRot.x = *x;
        m_targetRot.y = *y;
        m_targetRot.z = *z;
        while (m_targetRot.x > 359.0f) m_targetRot.x -= 360.0f;
        while (m_targetRot.x < 0.0f) m_targetRot.x += 360.0f;
        while (m_targetRot.y > 359.0f) m_targetRot.y -= 360.0f;
        while (m_targetRot.y < 0.0f) m_targetRot.y += 360.0f;
        while (m_targetRot.z > 359.0f) m_targetRot.z -= 360.0f;
        while (m_targetRot.z < 0.0f) m_targetRot.z += 360.0f;
        break;
    }
    case 0x27:
        m_rotateForever = 1;
        break;
    case 0x26:
        m_rotateForever = 0;
        break;
    case 0x28:
        if (b >= m_model->m_frameCount || b < 0) {
            Trace(a);
            ShowError("Invalid startFrame");
            b = 0;
        }
        if (c >= m_model->m_frameCount || c < 0) {
            Trace(a);
            ShowError("Invalid endFrame");
            c = m_model->m_frameCount - 1;
        }
        m_actions[a].first = b;
        m_actions[a].second = c;
        break;
    case 0x13:
        // BUG-MODEL-001: look up with find() before operator[] so an unknown action is not inserted.
        m_playing = 1;
        m_tick = 0;
        if (m_actions.find(a) == m_actions.end()) {
            ShowError("\xB8\xB8\xB5\xE9\xBE\xEE\xC1\xF8 \xBE\xD7\xBC\xC7\xC0\xCC \xBE\xF8\xC0\xBD");
            m_curAction = -1;
        } else {
            m_curAction = a;
            m_modelFrame = m_actions[m_curAction].first;
        }
        break;
    case 0x29:
        if (a == 0)
            a = 1;
        m_actionSpeed = a;
        break;
    case 0x32:
        m_repeat = a;
        break;
    case 0x30:
        m_playing = 0;
        m_modelFrame = a;
        if (m_modelFrame >= m_model->m_frameCount || m_modelFrame < 0)
            ShowError("Error SetFrame!!");
        break;
    case 0x31:
        m_playing = 0;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

IMPLEMENT_FACTORY_NAMED(C3dFieldEnemy, "3denemy")

C3dFieldEnemy::C3dFieldEnemy()
{
    m_touched = 0;
}

C3dFieldEnemy::~C3dFieldEnemy()
{
}

// Idle and turn now and then; walk to the player once it comes within
// 30, and back home when it got more than 120 away.
int C3dFieldEnemy::StateStep(int state)
{
    float dist = GetWorld()->DistanceToFocus(this);
    C2dActor* focus = GetWorld()->GetFocus();
    switch (state) {
    case 0:
        if (m_tick > 100) {
            SetState(1);
            m_rot.y = Rand(360);
        }
        if (m_tick > 20 && dist < 30.0f && m_speed > 0.0f) {
            SetState(1);
            FaceTo(focus->m_pos.x, focus->m_pos.z);
        }
        break;
    case 1:
        if (m_speed > 0.0f) {
            FaceTo(focus->m_pos.x, focus->m_pos.z);
            Walk(m_speed);
        }
        if (abs((int)(m_pos.x - m_destX)) + abs((int)(m_pos.z - m_destZ)) > 120) {
            FaceTo(m_destX, m_destZ);
            SetState(2);
        }
        break;
    case 2:
        Walk(m_speed * 1.2f);
        if (abs((int)(m_pos.x - m_destX)) + abs((int)(m_pos.z - m_destZ)) < 30)
            SetState(0);
        break;
    case 0x11:
        SetState(0);
        break;
    }
    return 1;
}

// Starts the battle (the ::Battle and ::Event lines) when the player,
// standing and not blinking, comes within 10 while no message, menu or
// script runs.
bool C3dFieldEnemy::Update()
{
    if (m_touched)
        return true;
    ApplyGravity(1.0f);
    Animate();
    MoveWithCollision();
    StateStep(m_state);
    if (g_gameFrame->m_game.m_fade)
        return true;
    CPlayer* player = (CPlayer*)GetWorld()->m_focus;
    if (!player->m_blink && !player->m_inAir
        && GetWorld()->DistanceToFocus(this) < 10.0f
        && !GetFrame()->m_messageState && !GetFrame()->m_choiceCount
        && !GetFrame()->m_playLock) {
        g_gameFrame->Message(this, 0, 0, m_battleLine, m_eventLine);
        m_touched = 1;
        m_visible = 0;
    }
    return true;
}

void C3dFieldEnemy::Animate()
{
    if (m_tick % m_ticksPerFrame == 0)
        m_modelFrame++;
    switch (m_state) {
    case 0:
        if (m_modelFrame > m_idleEnd)
            m_modelFrame = m_idleStart;
        break;
    case 1:
    case 2:
        if (m_modelFrame > m_walkEnd)
            m_modelFrame = m_walkStart;
        break;
    default:
        if (m_modelFrame >= m_model->m_frameCount)
            m_modelFrame = 0;
        break;
    }
    m_tick++;
}

IMPLEMENT_FACTORY_NAMED(CMacroActor3d, "macroactor3d")

CMacroActor3d::CMacroActor3d()
{
    m_modelFrame = 0;
    m_curAction = -1;
    m_actionSpeed = 1;
    m_rotateForever = 0;
    m_playing = 1;
    m_repeat = 0;
    m_gravity = 1.0f;
    m_spring = 1.0f;
    m_friction = 1.0f;
    m_rsxEffect = 0;
    m_effectToggle = 0;
    m_alphaOpaque = 0xFF;
    m_rot.Set(0.0f, 0.0f, 0.0f);
    SetState(0);
}

CMacroActor3d::~CMacroActor3d()
{
    m_actions.erase(m_actions.begin(), m_actions.end());
}

void CMacroActor3d::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;

    float scl = m_model->m_scale;
    CVector offs = m_model->m_offset;
    CMatrix matrix;
    matrix.SetScale(scl, scl, scl);
    matrix.Translate(offs);
    matrix.RotateY(DegToRad(m_rot.y));
    matrix.RotateX(DegToRad(m_rot.x));
    matrix.RotateZ(DegToRad(m_rot.z));
    matrix.Translate(m_pos);
    CMatrix world;
    world.Multiply(matrix, *view);

    // The light is baked into the face colours once per model resource.
    if (!m_model->m_lit) {
        CVector lightDir;
        CVector color;
        CVector ambient;
        lightDir.Set(1.0f, 1.0f, 0.0f);
        lightDir.Normalize();
        color.Set(1.0f, 1.0f, 1.0f);
        ambient.Set(0.45f, 0.45f, 0.45f);
        int shade = m_model->m_shadeType;
        int modelAlpha = m_model->m_alpha;
        m_model->GetRoot()->Light(world, m_modelFrame, lightDir, color, ambient, shade, modelAlpha);
        m_model->m_lit = 1;
    }

    int alpha = 0;
    int diffuse = 0xFFFFFFFF;
    if (m_model->m_alpha != 0xFF)
        alpha = 1;
    if (m_rsxEffect == 1 || m_rsxEffect == 2) {
        m_effectToggle = 1 - m_effectToggle;
        if (m_effectToggle) {
            alpha = 0;
            if (m_alphaOpaque != 0xFF) {
                alpha = 1;
                diffuse = m_alphaOpaque << 24;
            }
        }
    }
    DrawAnimNode(rc, world, m_modelFrame, m_model->GetRoot(), alpha, diffuse,
                 0, 0, m_rsxEffect, 0, 0, 1.0f, 1.0f);

}

// The gravity flag here is CMacroActor::m_lookMode, written by the
// messages 0x34 and 0x35 below.
bool CMacroActor3d::Update()
{
    Animate();
    RotateStep();
    if (m_lookMode == 1 && m_state != 0x11) {
        CVector old = m_pos;
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
        if (GetFrame()->GetWorld()->TestPoint(m_pos) == 3)
            m_pos = old;
        m_vel += m_accel;
        ApplyGravity(m_gravity);
        if (m_inAir == 0) {
            if (m_vel.y > 0.5) {
                m_vel.y = m_vel.y / -2.0f * m_spring;
                m_inAir = 1;
            }
            m_vel.x = m_vel.x / (1.5f * m_friction);
            m_vel.z = m_vel.z / (1.5f * m_friction);
        }
    }
    StateStep(m_state);
    return true;
}

void CMacroActor3d::Animate()
{
    if (!m_playing)
        return;
    m_tick++;
    if (m_tick % m_actionSpeed == 0)
        m_modelFrame++;
    if (m_curAction == -1) {
        m_modelFrame = 0;
        return;
    }
    if (m_modelFrame > m_actions[m_curAction].second) {
        if (m_repeat == 0) {
            m_modelFrame = m_actions[m_curAction].second;
            m_playing = 0;
        } else {
            m_modelFrame = m_actions[m_curAction].first;
        }
    }
}

void CMacroActor3d::RotateStep()
{
    if (m_rotateForever) {
        m_rot.x += m_rotSpeed.x;
        m_rot.y += m_rotSpeed.y;
        m_rot.z += m_rotSpeed.z;
        if (m_rot.x > 359.0f) m_rot.x -= 360.0f;
        if (m_rot.x < 0.0f) m_rot.x += 360.0f;
        if (m_rot.y > 359.0f) m_rot.y -= 360.0f;
        if (m_rot.y < 0.0f) m_rot.y += 360.0f;
        if (m_rot.z > 359.0f) m_rot.z -= 360.0f;
        if (m_rot.z < 0.0f) m_rot.z += 360.0f;
    } else {
        if (m_rot.x != m_targetRot.x) {
            if (abs((int)(m_rot.x - m_targetRot.x)) <= abs((int)m_rotSpeed.x))
                m_rot.x = m_targetRot.x;
            else
                m_rot.x += m_rotSpeed.x;
            if (m_rot.x > 359.0f) m_rot.x -= 360.0f;
            if (m_rot.x < 0.0f) m_rot.x += 360.0f;
        }
        if (m_rot.y != m_targetRot.y) {
            if (abs((int)(m_rot.y - m_targetRot.y)) <= abs((int)m_rotSpeed.y))
                m_rot.y = m_targetRot.y;
            else
                m_rot.y += m_rotSpeed.y;
            if (m_rot.y > 359.0f) m_rot.y -= 360.0f;
            if (m_rot.y < 0.0f) m_rot.y += 360.0f;
        }
        if (m_rot.z != m_targetRot.z) {
            if (abs((int)(m_rot.z - m_targetRot.z)) <= abs((int)m_rotSpeed.z))
                m_rot.z = m_targetRot.z;
            else
                m_rot.z += m_rotSpeed.z;
            if (m_rot.z > 359.0f) m_rot.z -= 360.0f;
            if (m_rot.z < 0.0f) m_rot.z += 360.0f;
        }
    }
}

int CMacroActor3d::StateStep(int state)
{
    switch (state) {
    case 0x11: {
        // moveaccel: fly until the target point starts to get farther.
        float before = Distance3d(m_target.x, m_target.y, m_target.z);
        m_pos += m_vel;
        m_vel += m_accel;
        if (Distance3d(m_target.x, m_target.y, m_target.z) > before)
            SetState(0);
        break;
    }
    }
    return 1;
}

void CMacroActor3d::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0xB:
        Reset();
        SetState(0);
        m_targetRot = m_rot;
        m_rotSpeed.Set(1.0f, 1.0f, 1.0f);
        m_targetRot = m_rot;
        break;
    case 0x34:
        m_lookMode = 1;
        break;
    case 0x35:
        m_lookMode = 0;
        break;
    case 0x36: {
        float* f = (float*)a;
        m_gravity = *f;
        break;
    }
    case 0x38: {
        float* f = (float*)a;
        m_spring = *f;
        break;
    }
    case 0x39: {
        float* f = (float*)a;
        m_friction = *f;
        break;
    }
    case 0x3A:
        m_rsxEffect = a;
        break;
    case 0x3B:
        if (a < 0 || a > 255)
            ShowError("Invalid Range");
        m_alphaOpaque = a;
        break;
    case 0x37: {
        float* v = (float*)a;
        m_vel = CVector(v[0], v[1], v[2]);
        break;
    }
    case 0x22: {
        float* v = (float*)a;
        m_vel = VectorTo(CVector(v[0], v[1], v[2]), v[3]);
        m_accel = VectorTo(CVector(v[0], v[1], v[2]), v[4]);
        m_target = CVector(v[0], v[1], v[2]);
        SetState(0x11);
        break;
    }
    case 0x23: {
        float* x = (float*)a;
        float* y = (float*)b;
        float* z = (float*)c;
        m_rot.x = *x;
        m_rot.y = *y;
        m_rot.z = *z;
        m_targetRot = m_rot;
        break;
    }
    case 0x24: {
        float* x = (float*)a;
        float* y = (float*)b;
        float* z = (float*)c;
        m_rotSpeed.x = *x;
        m_rotSpeed.y = *y;
        m_rotSpeed.z = *z;
        break;
    }
    case 0x25: {
        float* x = (float*)a;
        float* y = (float*)b;
        float* z = (float*)c;
        m_targetRot.x = *x;
        m_targetRot.y = *y;
        m_targetRot.z = *z;
        while (m_targetRot.x > 359.0f) m_targetRot.x -= 360.0f;
        while (m_targetRot.x < 0.0f) m_targetRot.x += 360.0f;
        while (m_targetRot.y > 359.0f) m_targetRot.y -= 360.0f;
        while (m_targetRot.y < 0.0f) m_targetRot.y += 360.0f;
        while (m_targetRot.z > 359.0f) m_targetRot.z -= 360.0f;
        while (m_targetRot.z < 0.0f) m_targetRot.z += 360.0f;
        break;
    }
    case 0x27:
        m_rotateForever = 1;
        break;
    case 0x26:
        m_rotateForever = 0;
        break;
    case 0x28:
        if (b >= m_model->m_frameCount || b < 0) {
            Trace(a);
            ShowError("Invalid startFrame");
            b = 0;
        }
        if (c >= m_model->m_frameCount || c < 0) {
            Trace(a);
            ShowError("Invalid endFrame");
            c = m_model->m_frameCount - 1;
        }
        m_actions[a].first = b;
        m_actions[a].second = c;
        break;
    case 0x13:
        // BUG-MODEL-001: look up with find() before operator[] so an unknown action is not inserted.
        m_playing = 1;
        m_tick = 0;
        if (m_actions.find(a) == m_actions.end()) {
            ShowError("\xB8\xB8\xB5\xE9\xBE\xEE\xC1\xF8 \xBE\xD7\xBC\xC7\xC0\xCC \xBE\xF8\xC0\xBD");
            m_curAction = -1;
        } else {
            m_curAction = a;
            m_modelFrame = m_actions[m_curAction].first;
        }
        break;
    case 0x32:
        m_repeat = a;
        m_playing = 1;
        break;
    case 0x29:
        if (a == 0)
            a = 1;
        m_actionSpeed = a;
        break;
    case 0x30:
        m_playing = 0;
        m_modelFrame = a;
        if (m_modelFrame >= m_model->m_frameCount || m_modelFrame < 0)
            ShowError("Error SetFrame!!");
        break;
    case 0x31:
        m_playing = 0;
        break;
    default:
        CMacroActor::Message(sender, msg, a, b, c);
        break;
    }
}
