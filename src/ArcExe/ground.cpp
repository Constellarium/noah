// ground.cpp - the three map resources and the ground pick list:
//   - C3dGround, the textured ground mesh (.gnd);
//   - C3dAttr, the walk grid and height map (.gat);
//   - C3dWorldRes, the world file (.rsw) that names both and lists the
//     placed objects;
//   - C3dGroundPickInfo / CGroundPick, the projected ground triangles of
//     the last frame, used to find the tile under the mouse.

#include "Common.h"
#include <fstream>
// <strstream> is not used here, but the original included it: its ostrstream
// constructors instantiate basic_ostream's constructor early, so the
// original writes the basic_ostream constructor right after the basic_ofstream constructor.
#include <strstream>
#include <math.h>
#include "Attr.h"
#include "Texture.h"
#include "RC.h"
// WorldRes.h after RC.h: the original writes the RC container members
// before the list<CRsw*> push_backs.
#include "WorldRes.h"
// Ground.h comes after RC.h: list<C3dGroundPickInfo*> is instantiated after
// the RC containers, so _Destroy<C3dGroundPickInfo*> is the last template
// before use_facet<codecvt> and takes the deviant checksum, as in the
// original.
#include "Ground.h"
// ArcturusFrame.h after Ground.h: C3dGround::Load uses GetCell and
// HasWorldValue first, and the original writes GetCell first.
#include "ArcturusFrame.h"
#include "App.h"
#include "DataFile.h"
#include "MemFile.h"
#include "ResMgr.h"
#include "Actor3d.h"

#if defined(ARC_RELEASE_CHINA)
// China only: the 40-byte copy of the world's
// script name that C3dWorldRes::Load writes and
// nothing reads. Its .bss slot is after s_resourceC3dGround.
// This file's uninitialised .bss comes out in reverse declaration order
// (precompiled-header build), so it is declared here, before every registrar, at file
// scope.
static char s_scrName[0x28];
#endif

// --------------------------------------------------------------------
// C3dGround

C3dGroundCell::C3dGroundCell()
{
}

IMPLEMENT_RESOURCE(C3dGround, "gnd", ".\\")

C3dGround::C3dGround()
{
    m_cells = 0;
    m_flags = 0;
    m_width = 0;
    m_height = 0;
    m_tileSize = 10;
    m_waterAnimTicks = 3;
    m_wavePitch = 0x32;
    m_waveSpeed = 2;
    m_waterHeight = 1.0f;
    m_alpha = 0xFF;
}

C3dGround::~C3dGround()
{
    Free();
}

void C3dGround::Alloc(int w, int h)
{
    Free();
    m_cells = new C3dGroundCell[w * h];
    m_flags = new C3dGroundCellFlags[w * h];
    m_width = w;
    m_height = h;
    if (g_gameFrame)
        m_alpha = atoi(g_gameFrame->GetWorldValue("gndopacity").c_str());
}

void C3dGround::Free()
{
    if (m_cells) {
        for (int i = 0; i < m_width * m_height; i++) {
            C3dGroundCell* cell = &m_cells[i];
            if (cell->m_top.tex)
                g_textures.Unlock(cell->m_top.tex);
            if (cell->m_front.tex)
                g_textures.Unlock(cell->m_front.tex);
            if (cell->m_side.tex)
                g_textures.Unlock(cell->m_side.tex);
        }
        delete[] m_cells;
        m_cells = 0;
    }
    if (m_flags) {
        delete[] m_flags;
        m_flags = 0;
    }
    m_width = 0;
    m_height = 0;
}

// The texture names of the last loaded ground (bug: no bounds
// checks).
static std::string s_gndTextures[1000];

// The cell record of a .gnd file (0x84 bytes).
struct CGndCellRecord
{
    int    top;                     // +0x00 texture indices, -1: none
    int    side;                    // +0x04
    int    front;                   // +0x08
    float  height[4];               // +0x0C
    DWORD  colour;                  // +0x1C
    DWORD  m_20;                    // +0x20
    CGndUV topUV[4];                // +0x24
    CGndUV sideUV[4];               // +0x44
    CGndUV frontUV[4];              // +0x64
};

bool C3dGround::Load(const char* name)
{
    CDataFile foe;
    CMemFile num;
    foe.Open(name, 0);
    num.Load(&foe);
    foe.Close();

    int res, width, ret;
    num.Read(&res, 4);
    num.Read(&width, 4);
    num.Read(&ret, 4);

    // BUG-RES-002: reject texture counts that exceed the 1000-entry s_gndTextures table.
    if (res < 0 || res > 1000) {
        ShowError("Illegal File Format");
        num.Free();
        return false;
    }

    char buf[80];
    int i;
    int heal;
    CGndCellRecord rec;
    C3dGroundCell* cell;
    int k;
    for (i = 0; i < res; i++) {
        num.Read(buf, 0x50);
        s_gndTextures[i] = std::string(buf);
    }

    Alloc(width, ret);
    for (i = 0; i < m_height; i++) {
        for (heal = 0; heal < m_width; heal++) {
            num.Read(&rec, 0x84);
            cell = GetCell(heal, i);

            // BUG-RES-002: treat out-of-range cell texture indices as no texture.
            if (rec.top < 0 || rec.top >= res) {
                cell->m_top.tex = 0;
                m_flags[i * m_width + heal].top = 0;
            } else if (g_gameFrame->HasWorldValue(s_gndTextures[rec.top])) {
                cell->m_top.tex = g_textures.GetOrLoad(s_gndTextures[rec.top].c_str(), 1);
                g_textures.Lock(cell->m_top.tex);
                m_flags[i * m_width + heal].top = 1;
            } else {
                cell->m_top.tex = g_textures.GetOrLoad(s_gndTextures[rec.top].c_str(), 0);
                g_textures.Lock(cell->m_top.tex);
                m_flags[i * m_width + heal].top = 0;
            }

            if (rec.front < 0 || rec.front >= res) {
                cell->m_front.tex = 0;
                m_flags[i * m_width + heal].front = 0;
            } else if (g_gameFrame->HasWorldValue(s_gndTextures[rec.front])) {
                cell->m_front.tex = g_textures.GetOrLoad(s_gndTextures[rec.front].c_str(), 1);
                g_textures.Lock(cell->m_front.tex);
                m_flags[i * m_width + heal].front = 1;
            } else {
                cell->m_front.tex = g_textures.GetOrLoad(s_gndTextures[rec.front].c_str(), 0);
                g_textures.Lock(cell->m_front.tex);
                m_flags[i * m_width + heal].front = 0;
            }

            if (rec.side < 0 || rec.side >= res) {
                cell->m_side.tex = 0;
                m_flags[i * m_width + heal].side = 0;
            } else if (g_gameFrame->HasWorldValue(s_gndTextures[rec.side])) {
                cell->m_side.tex = g_textures.GetOrLoad(s_gndTextures[rec.side].c_str(), 1);
                g_textures.Lock(cell->m_side.tex);
                m_flags[i * m_width + heal].side = 1;
            } else {
                cell->m_side.tex = g_textures.GetOrLoad(s_gndTextures[rec.side].c_str(), 0);
                g_textures.Lock(cell->m_side.tex);
                m_flags[i * m_width + heal].side = 0;
            }

            for (k = 0; k < 4; k++) {
                cell->m_top.uv[k] = rec.topUV[k];
                cell->m_side.uv[k] = rec.sideUV[k];
                cell->m_front.uv[k] = rec.frontUV[k];
            }
            cell->m_colour = rec.colour;
            cell->m_14 = rec.m_20;
            cell->height[0] = rec.height[0];
            cell->height[1] = rec.height[1];
            cell->height[2] = rec.height[2];
            cell->height[3] = rec.height[3];
        }
    }
    num.Free();
    return true;
}

void C3dGround::BuildLighting(const CVector& dir, const CVector& color,
                              const CVector& ambient)
{
    int i, j, k;
    // Pass 1: the face normals of the two top triangles and the wall
    // normals, from the corner heights.
    for (i = 0; i < m_height - 1; i++) {
        for (j = 0; j < m_width - 1; j++) {
            C3dGroundCell* cell = &m_cells[j + i * m_width];
            C3dGroundCell* right = &m_cells[j + 1 + i * m_width];
            C3dGroundCell* lower = &m_cells[j + (i + 1) * m_width];
            C3dGroundCell* diag = &m_cells[j + 1 + (i + 1) * m_width];
            CVector points[4];
            points[0].Set(0, cell->height[0], 0);
            points[1].Set((float)m_tileSize, cell->height[1], 0);
            points[2].Set(0, cell->height[2], (float)m_tileSize);
            points[3].Set((float)m_tileSize, cell->height[3], (float)m_tileSize);
            cell->m_normal1.Cross(points[2] - points[1], points[2] - points[0]);
            cell->m_normal1.Normalize();
            cell->m_normal2.Cross(points[3] - points[1], points[3] - points[2]);
            cell->m_normal2.Normalize();
            if (cell->height[2] < lower->height[0])
                cell->m_frontNormal.Set(0, 0, -1.0f);
            else
                cell->m_frontNormal.Set(0, 0, 1.0f);
            if (cell->height[1] < right->height[0])
                cell->m_sideNormal.Set(-1.0f, 0, 0);
            else
                cell->m_sideNormal.Set(1.0f, 0, 0);
        }
    }

    // Pass 2: the lit colours of the three surfaces.
    DWORD alpha = m_alpha;
    alpha <<= 24;
    for (i = 0; i < m_height; i++) {
        for (j = 0; j < m_width; j++) {
            C3dGroundCell* cell = GetCell(j, i);
            CVector n;
            n = cell->m_normal1;
            if (j > 0) {
                C3dGroundCell* left = GetCell(j - 1, i);
                n += left->m_normal1;
                n += left->m_normal2;
                if (i > 0) {
                    C3dGroundCell* ul = GetCell(j - 1, i - 1);
                    n += ul->m_normal2;
                }
            }
            if (i > 0) {
                C3dGroundCell* up = GetCell(j, i - 1);
                n += up->m_normal1;
                n += up->m_normal2;
            }
            n.Normalize();
            float ret, idx, d3, r, lo, b;
            int tmp, res, aux;
            ret = n.x * dir.x + n.y * dir.y + n.z * dir.z;
            if (ret < 0) ret = 0;
            if (ret > 1.0f) ret = 1.0f;
            r = ret * color.x + ambient.x;
            if (r > 1.0f) r = 1.0f;
            lo = ret * color.y + ambient.y;
            if (lo > 1.0f) lo = 1.0f;
            b = ret * color.z + ambient.z;
            if (b > 1.0f) b = 1.0f;
            tmp = (((cell->m_colour >> 16) & 0xFF) * r);
            res = (((cell->m_colour >> 8) & 0xFF) * lo);
            aux = ((cell->m_colour & 0xFF) * b);
            if (m_flags[i * m_width + j].top)
                cell->m_topColour = alpha | (tmp << 16) | (res << 8) | aux;
            else
                cell->m_topColour = (tmp << 16) | 0xFF000000 | (res << 8) | aux;

            idx = cell->m_frontNormal.x * dir.x + cell->m_frontNormal.y * dir.y + cell->m_frontNormal.z * dir.z;
            if (idx < 0) idx = 0;
            if (idx > 1.0f) idx = 1.0f;
            r = idx * color.x + ambient.x;
            if (r > 1.0f) r = 1.0f;
            lo = idx * color.y + ambient.y;
            if (lo > 1.0f) lo = 1.0f;
            b = idx * color.z + ambient.z;
            if (b > 1.0f) b = 1.0f;
            tmp = r * 255.0f;
            res = lo * 255.0f;
            aux = b * 255.0f;
            if (m_flags[i * m_width + j].front)
                cell->m_frontColour = alpha | (tmp << 16) | (res << 8) | aux;
            else
                cell->m_frontColour = (tmp << 16) | 0xFF000000 | (res << 8) | aux;

            d3 = cell->m_sideNormal.x * dir.x + cell->m_sideNormal.y * dir.y + cell->m_sideNormal.z * dir.z;
            if (d3 < 0) d3 = 0;
            if (d3 > 1.0f) d3 = 1.0f;
            r = d3 * color.x + ambient.x;
            if (r > 1.0f) r = 1.0f;
            lo = d3 * color.y + ambient.y;
            if (lo > 1.0f) lo = 1.0f;
            b = d3 * color.z + ambient.z;
            if (b > 1.0f) b = 1.0f;
            tmp = r * 255.0f;
            res = lo * 255.0f;
            aux = b * 255.0f;
            if (m_flags[i * m_width + j].side)
                cell->m_sideColour = alpha | (tmp << 16) | (res << 8) | aux;
            else
                cell->m_sideColour = (tmp << 16) | 0xFF000000 | (res << 8) | aux;

        }
    }

    // Pass 3: copy colours and texture coordinates into the vertices.
    for (i = 0; i < m_height - 1; i++) {
        for (j = 0; j < m_width - 1; j++) {
            C3dGroundCell* num = &m_cells[j + i * m_width];
            C3dGroundCell* cr = &m_cells[j + 1 + i * m_width];
            C3dGroundCell* cd = &m_cells[j + (i + 1) * m_width];
            C3dGroundCell* cdr = &m_cells[j + 1 + (i + 1) * m_width];
            if (num->m_top.tex) {
                C3dGroundTri* t = &num->m_tris[0];
                for (k = 0; k < 3; k++) {
                    t->v[k].tu = num->m_top.uv[k].u;
                    t->v[k].tv = num->m_top.uv[k].v;
                }
                t->v[0].color = num->m_topColour;
                t->v[1].color = (num->m_topColour & 0xFF000000) + (cr->m_topColour & 0xFFFFFF);
                t->v[2].color = (num->m_topColour & 0xFF000000) + (cd->m_topColour & 0xFFFFFF);
                C3dGroundTri* tmp = &num->m_tris[1];
                tmp->v[1].color = (num->m_topColour & 0xFF000000) + (cdr->m_topColour & 0xFFFFFF);
                tmp->v[1].tu = num->m_top.uv[3].u;
                tmp->v[1].tv = num->m_top.uv[3].v;
                tmp->v[0].color = (num->m_topColour & 0xFF000000) + (cr->m_topColour & 0xFFFFFF);
                tmp->v[0].tu = num->m_top.uv[1].u;
                tmp->v[0].tv = num->m_top.uv[1].v;
                tmp->v[2].color = (num->m_topColour & 0xFF000000) + (cd->m_topColour & 0xFFFFFF);
                tmp->v[2].tu = num->m_top.uv[2].u;
                tmp->v[2].tv = num->m_top.uv[2].v;
            }
            if (num->m_front.tex) {
                C3dGroundTri* t = &num->m_tris[2];
                for (k = 0; k < 3; k++) {
                    t->v[k].color = num->m_frontColour;
                    t->v[k].tu = num->m_front.uv[k].u;
                    t->v[k].tv = num->m_front.uv[k].v;
                }
                C3dGroundTri* tmp = &num->m_tris[3];
                for (k = 0; k < 3; k++) {
                    tmp->v[k].color = num->m_frontColour;
                    tmp->v[k].tu = num->m_front.uv[k + 1].u;
                    tmp->v[k].tv = num->m_front.uv[k + 1].v;
                }
            }
            if (num->m_side.tex) {
                C3dGroundTri* t = &num->m_tris[4];
                for (k = 0; k < 3; k++) {
                    t->v[k].color = num->m_sideColour;
                    t->v[k].tu = num->m_side.uv[k].u;
                    t->v[k].tv = num->m_side.uv[k].v;
                }
                C3dGroundTri* tmp = &num->m_tris[5];
                for (k = 0; k < 3; k++) {
                    tmp->v[k].color = num->m_sideColour;
                    tmp->v[k].tu = num->m_side.uv[k + 1].u;
                    tmp->v[k].tv = num->m_side.uv[k + 1].v;
                }
            }
        }
    }
}

void C3dGround::RelightCell(const CVector& dir, const CVector& color,
                            const CVector& ambient, int x, int z)
{
    if (x >= m_width - 1 || x < 0)
        return;
    if (z >= m_height - 1 || z < 0)
        return;

    C3dGroundCell* cell = &m_cells[x + z * m_width];
    C3dGroundCell* right = &m_cells[x + 1 + z * m_width];
    C3dGroundCell* lower = &m_cells[x + (z + 1) * m_width];
    C3dGroundCell* diag = &m_cells[x + 1 + (z + 1) * m_width];
    CVector points[4];
    points[0].Set(0, cell->height[0], 0);
    points[1].Set((float)m_tileSize, cell->height[1], 0);
    points[2].Set(0, cell->height[2], (float)m_tileSize);
    points[3].Set((float)m_tileSize, cell->height[3], (float)m_tileSize);
    cell->m_normal1.Cross(points[2] - points[1], points[2] - points[0]);
    cell->m_normal1.Normalize();
    cell->m_normal2.Cross(points[3] - points[1], points[3] - points[2]);
    cell->m_normal2.Normalize();
    if (cell->height[2] < lower->height[0])
        cell->m_frontNormal.Set(0, 0, -1.0f);
    else
        cell->m_frontNormal.Set(0, 0, 1.0f);
    if (cell->height[1] < right->height[0])
        cell->m_sideNormal.Set(-1.0f, 0, 0);
    else
        cell->m_sideNormal.Set(1.0f, 0, 0);

    DWORD alpha = m_alpha;
    alpha <<= 24;
    {
        C3dGroundCell* cell = GetCell(x, z);
        CVector n;
        n = cell->m_normal1;
        if (x > 0) {
            C3dGroundCell* left = GetCell(x - 1, z);
            n += left->m_normal1;
            n += left->m_normal2;
            if (z > 0) {
                C3dGroundCell* ul = GetCell(x - 1, z - 1);
                n += ul->m_normal2;
            }
        }
        if (z > 0) {
            C3dGroundCell* up = GetCell(x, z - 1);
            n += up->m_normal1;
            n += up->m_normal2;
        }
        n.Normalize();
        float ret, idx, d3, r, lo, b;
        int tmp, res, aux;
        ret = n.x * dir.x + n.y * dir.y + n.z * dir.z;
        if (ret < 0) ret = 0;
        if (ret > 1.0f) ret = 1.0f;
        r = ret * color.x + ambient.x;
        if (r > 1.0f) r = 1.0f;
        lo = ret * color.y + ambient.y;
        if (lo > 1.0f) lo = 1.0f;
        b = ret * color.z + ambient.z;
        if (b > 1.0f) b = 1.0f;
        tmp = (((cell->m_colour >> 16) & 0xFF) * r);
        res = (((cell->m_colour >> 8) & 0xFF) * lo);
        aux = ((cell->m_colour & 0xFF) * b);
        if (m_flags[z * m_width + x].top)
            cell->m_topColour = alpha | (tmp << 16) | (res << 8) | aux;
        else
            cell->m_topColour = (tmp << 16) | 0xFF000000 | (res << 8) | aux;

        idx = cell->m_frontNormal.x * dir.x + cell->m_frontNormal.y * dir.y + cell->m_frontNormal.z * dir.z;
        if (idx < 0) idx = 0;
        if (idx > 1.0f) idx = 1.0f;
        r = idx * color.x + ambient.x;
        if (r > 1.0f) r = 1.0f;
        lo = idx * color.y + ambient.y;
        if (lo > 1.0f) lo = 1.0f;
        b = idx * color.z + ambient.z;
        if (b > 1.0f) b = 1.0f;
        tmp = r * 255.0f;
        res = lo * 255.0f;
        aux = b * 255.0f;
        if (m_flags[z * m_width + x].front)
            cell->m_frontColour = alpha | (tmp << 16) | (res << 8) | aux;
        else
            cell->m_frontColour = (tmp << 16) | 0xFF000000 | (res << 8) | aux;

        d3 = cell->m_sideNormal.x * dir.x + cell->m_sideNormal.y * dir.y + cell->m_sideNormal.z * dir.z;
        if (d3 < 0) d3 = 0;
        if (d3 > 1.0f) d3 = 1.0f;
        r = d3 * color.x + ambient.x;
        if (r > 1.0f) r = 1.0f;
        lo = d3 * color.y + ambient.y;
        if (lo > 1.0f) lo = 1.0f;
        b = d3 * color.z + ambient.z;
        if (b > 1.0f) b = 1.0f;
        tmp = r * 255.0f;
        res = lo * 255.0f;
        aux = b * 255.0f;
        if (m_flags[z * m_width + x].side)
            cell->m_sideColour = alpha | (tmp << 16) | (res << 8) | aux;
        else
            cell->m_sideColour = (tmp << 16) | 0xFF000000 | (res << 8) | aux;

    }

    {
        C3dGroundCell* num = &m_cells[x + z * m_width];
        C3dGroundCell* cr = &m_cells[x + 1 + z * m_width];
        C3dGroundCell* cd = &m_cells[x + (z + 1) * m_width];
        C3dGroundCell* ret = &m_cells[x + 1 + (z + 1) * m_width];
        int i;
        if (num->m_top.tex) {
            C3dGroundTri* t = &num->m_tris[0];
            for (i = 0; i < 3; i++) {
                t->v[i].tu = num->m_top.uv[i].u;
                t->v[i].tv = num->m_top.uv[i].v;
            }
            t->v[0].color = num->m_topColour;
            t->v[1].color = (num->m_topColour & 0xFF000000) + (cr->m_topColour & 0xFFFFFF);
            t->v[2].color = (num->m_topColour & 0xFF000000) + (cd->m_topColour & 0xFFFFFF);
            C3dGroundTri* tmp = &num->m_tris[1];
            tmp->v[1].color = (num->m_topColour & 0xFF000000) + (ret->m_topColour & 0xFFFFFF);
            tmp->v[1].tu = num->m_top.uv[3].u;
            tmp->v[1].tv = num->m_top.uv[3].v;
            tmp->v[0].color = (num->m_topColour & 0xFF000000) + (cr->m_topColour & 0xFFFFFF);
            tmp->v[0].tu = num->m_top.uv[1].u;
            tmp->v[0].tv = num->m_top.uv[1].v;
            tmp->v[2].color = (num->m_topColour & 0xFF000000) + (cd->m_topColour & 0xFFFFFF);
            tmp->v[2].tu = num->m_top.uv[2].u;
            tmp->v[2].tv = num->m_top.uv[2].v;
        }
        if (num->m_front.tex) {
            C3dGroundTri* t = &num->m_tris[2];
            for (i = 0; i < 3; i++) {
                t->v[i].color = num->m_frontColour;
                t->v[i].tu = num->m_front.uv[i].u;
                t->v[i].tv = num->m_front.uv[i].v;
            }
            C3dGroundTri* tmp = &num->m_tris[3];
            for (i = 0; i < 3; i++) {
                tmp->v[i].color = num->m_frontColour;
                tmp->v[i].tu = num->m_front.uv[i + 1].u;
                tmp->v[i].tv = num->m_front.uv[i + 1].v;
            }
        }
        if (num->m_side.tex) {
            C3dGroundTri* t = &num->m_tris[4];
            for (i = 0; i < 3; i++) {
                t->v[i].color = num->m_sideColour;
                t->v[i].tu = num->m_side.uv[i].u;
                t->v[i].tv = num->m_side.uv[i].v;
            }
            C3dGroundTri* tmp = &num->m_tris[5];
            for (i = 0; i < 3; i++) {
                tmp->v[i].color = num->m_sideColour;
                tmp->v[i].tu = num->m_side.uv[i + 1].u;
                tmp->v[i].tv = num->m_side.uv[i + 1].v;
            }
        }
    }
}

float C3dGround::GetHeight(float x, float z)
{
    float k = (float)m_tileSize;
    int cx = (int)((m_width * k / 2 + x) / k);
    int cz = (int)((m_height * k / 2 + z) / k);
    if (cx < 0 || cz < 0 || cx >= m_width || cz >= m_height)
        return 0;
    C3dGroundCell* num = GetCell(cx, cz);
    float dx = m_width * k / 2 + x - cx * k;
    float dz = m_height * k / 2 + z - cz * k;
    float a = (num->height[2] - num->height[0]) * dz / k + num->height[0];
    float b;
    return ((b = (num->height[3] - num->height[1]) * dz / k + num->height[1]) - a) * dx / k + a;
}

int C3dGround::GetCellColour(float x, float z)
{
    float size = (float)m_tileSize;
    int idx = (int)((m_width * size / 2 + x) / size);
    int cz = (int)((m_height * size / 2 + z) / size);
    if (idx < 0 || cz < 0 || idx >= m_width || cz >= m_height) {
        Trace((int)x);
        Trace((int)z);
        return -1;
    }
    return GetCell(idx, cz)->m_colour;
}

// The nearest view depth a ground vertex is projected at is RC.h's CLIP_NEAR:
// the original's loads go to the middle of this file's own
// FAR_PLANE/CLIP_NEAR/NEAR_PLANE triple, and there is no separate 10.0.

// Draw the ground. The
// start area is where the four screen corner rays meet the plane y = 0,
// plus the point below the screen centre at the camera's own height; it
// grows one cell per side for as long as a cell on that side is on screen.
void C3dGround::Draw(CRC* rc, CMatrix* view, float height, float waterLevel,
                     int waterSet, int waveAmp, int margin,
                     CGroundPick* pick, int cursorX, int cursorZ)
{
    // Zero-initialised: the original has them after C3dGround's registrar,
    // in this order, i.e. in the second (declaration-order) .bss group.
    static int s_waterFrame = 0;    // 006B3740
    static int s_wavePhase = 0;     // 006B3744

    if (pick)
        pick->Clear();

    s_waterFrame++;
    if (s_waterFrame >= m_waterAnimTicks * 32)
        s_waterFrame = 0;
    char pow[20];
    int pos, tgt;
    if (s_waterFrame / m_waterAnimTicks < 10)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        sprintf(pow, "\xbf\xf6\xc5\xcd\\water%d0%d.bmp", waterSet, s_waterFrame / m_waterAnimTicks);
#else
        sprintf(pow, "wate\\water%d0%d.bmp", waterSet, s_waterFrame / m_waterAnimTicks);
#endif
    else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        sprintf(pow, "\xbf\xf6\xc5\xcd\\water%d%d.bmp", waterSet, s_waterFrame / m_waterAnimTicks);
#else
        sprintf(pow, "wate\\water%d%d.bmp", waterSet, s_waterFrame / m_waterAnimTicks);
#endif
    CTexture* foe = g_textures.GetOrLoad(pow, 0);
    s_wavePhase += m_waveSpeed;

    CMatrix hit;
    hit.SetInverse3x3(*view);
    float val = -rc->m_halfWidth / (rc->m_projScaleX * rc->m_aspect);
    float zone = rc->m_halfWidth / (rc->m_projScaleX * rc->m_aspect);
    float act = -rc->m_halfHeight / rc->m_proj08;
    float dst = rc->m_halfHeight / rc->m_proj08;
#if defined(ARC_FAMILY_2001)
    float negY = -hit.m[3][1];      // placeholder name
#endif

    float cx, cy, tmp2;
#if defined(ARC_FAMILY_2001)
    tmp2 = negY / (val * hit.m[0][1] + act * hit.m[1][1] + hit.m[2][1]);
#else
    tmp2 = -hit.m[3][1] / (val * hit.m[0][1] + act * hit.m[1][1] + hit.m[2][1]);
#endif
    cx = val * tmp2;
    cy = act * tmp2;
    float buf = cx * hit.m[0][0] + cy * hit.m[1][0] + tmp2 * hit.m[2][0] + hit.m[3][0];
    float heal = cx * hit.m[0][2] + cy * hit.m[1][2] + tmp2 * hit.m[2][2] + hit.m[3][2];
#if defined(ARC_FAMILY_2001)
    tmp2 = negY / (zone * hit.m[0][1] + act * hit.m[1][1] + hit.m[2][1]);
#else
    tmp2 = -hit.m[3][1] / (zone * hit.m[0][1] + act * hit.m[1][1] + hit.m[2][1]);
#endif
    cx = zone * tmp2;
    cy = act * tmp2;
    float aux = cx * hit.m[0][0] + cy * hit.m[1][0] + tmp2 * hit.m[2][0] + hit.m[3][0];
    float k = cx * hit.m[0][2] + cy * hit.m[1][2] + tmp2 * hit.m[2][2] + hit.m[3][2];
#if defined(ARC_FAMILY_2001)
    tmp2 = negY / (val * hit.m[0][1] + dst * hit.m[1][1] + hit.m[2][1]);
#else
    tmp2 = -hit.m[3][1] / (val * hit.m[0][1] + dst * hit.m[1][1] + hit.m[2][1]);
#endif
    cx = val * tmp2;
    cy = dst * tmp2;
    float cnt = cx * hit.m[0][0] + cy * hit.m[1][0] + tmp2 * hit.m[2][0] + hit.m[3][0];
    float obj = cx * hit.m[0][2] + cy * hit.m[1][2] + tmp2 * hit.m[2][2] + hit.m[3][2];
    int me, n;
#if defined(ARC_FAMILY_2001)
    tmp2 = negY / (zone * hit.m[0][1] + dst * hit.m[1][1] + hit.m[2][1]);
#else
    tmp2 = -hit.m[3][1] / (zone * hit.m[0][1] + dst * hit.m[1][1] + hit.m[2][1]);
#endif
    cx = zone * tmp2;
    cy = dst * tmp2;
    float flag = cx * hit.m[0][0] + cy * hit.m[1][0] + tmp2 * hit.m[2][0] + hit.m[3][0];
    float base = cx * hit.m[0][2] + cy * hit.m[1][2] + tmp2 * hit.m[2][2] + hit.m[3][2];
    tmp2 = (height - hit.m[3][1]) / (dst * hit.m[1][1] + hit.m[2][1]);
    cx = 0;
    cy = dst * tmp2;
    float ret = cx * hit.m[0][0] + cy * hit.m[1][0] + tmp2 * hit.m[2][0] + hit.m[3][0];
    float id = cx * hit.m[0][2] + cy * hit.m[1][2] + tmp2 * hit.m[2][2] + hit.m[3][2];

    float minX = min(min(min(buf, aux), min(cnt, flag)), ret);
    float maxX = max(max(max(buf, aux), max(cnt, flag)), ret);
    float minZ = min(min(min(heal, k), min(obj, base)), id);
    float maxZ = max(max(max(heal, k), max(obj, base)), id);
    int num = (int)min(m_width - 1, max(0, (m_width * m_tileSize / 2 + minX) / m_tileSize - margin));
    int ok = (int)max(0, min(m_width - 1, (m_width * m_tileSize / 2 + maxX) / m_tileSize + margin));
    int tmp = (int)min(m_height - 1, max(0, (m_height * m_tileSize / 2 + minZ) / m_tileSize - margin));
    int lo = (int)max(0, min(m_height - 1, (m_height * m_tileSize / 2 + maxZ) / m_tileSize + margin));

    CVector mine[4];
    CVector one[4];
    CVector low;
    float cur;
    while (1) {
        me = 0;
        n = 0;
        // The top row.
        pos = tmp;
        for (tgt = num; tgt <= ok; tgt++) {
            C3dGroundCell* cell = &m_cells[tgt + pos * m_width];
            mine[0].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[0], (float)(pos - m_height / 2) * m_tileSize);
            mine[1].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[1], (float)(pos - m_height / 2) * m_tileSize);
            mine[2].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[2], (float)(pos + 1 - m_height / 2) * m_tileSize);
            mine[3].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(pos + 1 - m_height / 2) * m_tileSize);
            for (int i = 0; i < 4; i++) {
                low.Transform(mine[i], *view);
                if (low.z < CLIP_NEAR)
                    low.z = CLIP_NEAR;
                cur = 1.0f / low.z;
                float sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                float sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                if (sx < rc->m_width && sx >= 0 && sy < rc->m_height && sy >= 0) {
                    me |= 1;
                    goto left_column;
                }
            }
        }
left_column:
        tgt = num;
        for (pos = tmp + 1; pos <= lo; pos++) {
            C3dGroundCell* cell = &m_cells[tgt + pos * m_width];
            mine[0].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[0], (float)(pos - m_height / 2) * m_tileSize);
            mine[1].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[1], (float)(pos - m_height / 2) * m_tileSize);
            mine[2].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[2], (float)(pos + 1 - m_height / 2) * m_tileSize);
            mine[3].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(pos + 1 - m_height / 2) * m_tileSize);
            for (int i = 0; i < 4; i++) {
                low.Transform(mine[i], *view);
                if (low.z < CLIP_NEAR)
                    low.z = CLIP_NEAR;
                cur = 1.0f / low.z;
                float sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                float sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                if (sx < rc->m_width && sx >= 0 && sy < rc->m_height && sy >= 0) {
                    me |= 2;
                    goto right_column;
                }
            }
        }
right_column:
        tgt = ok;
        for (pos = tmp + 1; pos <= lo; pos++) {
            C3dGroundCell* cell = &m_cells[tgt + pos * m_width];
            mine[0].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[0], (float)(pos - m_height / 2) * m_tileSize);
            mine[1].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[1], (float)(pos - m_height / 2) * m_tileSize);
            mine[2].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[2], (float)(pos + 1 - m_height / 2) * m_tileSize);
            mine[3].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(pos + 1 - m_height / 2) * m_tileSize);
            for (int i = 0; i < 4; i++) {
                low.Transform(mine[i], *view);
                if (low.z < CLIP_NEAR)
                    low.z = CLIP_NEAR;
                cur = 1.0f / low.z;
                float sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                float sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                if (sx < rc->m_width && sx >= 0 && sy < rc->m_height && sy >= 0) {
                    me |= 4;
                    goto bottom_row;
                }
            }
        }
bottom_row:
        pos = lo;
        for (tgt = num + 1; tgt < ok; tgt++) {
            C3dGroundCell* cell = &m_cells[tgt + pos * m_width];
            mine[0].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[0], (float)(pos - m_height / 2) * m_tileSize);
            mine[1].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[1], (float)(pos - m_height / 2) * m_tileSize);
            mine[2].Set((float)(tgt - m_width / 2) * m_tileSize, cell->height[2], (float)(pos + 1 - m_height / 2) * m_tileSize);
            mine[3].Set((float)(tgt + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(pos + 1 - m_height / 2) * m_tileSize);
            for (int i = 0; i < 4; i++) {
                low.Transform(mine[i], *view);
                if (low.z < CLIP_NEAR)
                    low.z = CLIP_NEAR;
                cur = 1.0f / low.z;
                float sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                float sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                if (sx < rc->m_width && sx >= 0 && sy < rc->m_height && sy >= 0) {
                    me |= 8;
                    goto scanned;
                }
            }
        }
scanned:
        if (me == 0)
            break;
        if (me & 1)
            tmp--;
        if (me & 2)
            num--;
        if (me & 4)
            ok++;
        if (me & 8)
            lo++;
        if (num < 1) {
            n |= 2;
            num = 1;
        }
        if (tmp < 1) {
            n |= 1;
            tmp = 1;
        }
        if (ok > m_width - 2) {
            n |= 4;
            ok = m_width - 2;
        }
        if (lo > m_height - 2) {
            n |= 8;
            lo = m_height - 2;
        }
        if (me == n)
            break;
    }

    CScreenVertex idx[4];
    CScreenVertex res[4];
    int zz;
    float mate, yes, spot;
    int two;
    float waveSin[361];
    bool waveSinReady[361] = {};
    auto reduceWaveAngle = [](int angle) {
        if (angle > 360) {
            angle %= 360;
            if (angle == 0)
                angle = 360;
        }
        return angle;
    };
    auto cachedWaveSin = [&](int angle) {
        angle = reduceWaveAngle(angle);
        if (angle < 0 || angle > 360)
            return sin(DegToRad(angle));
        if (!waveSinReady[angle]) {
            waveSin[angle] = sin(DegToRad(angle));
            waveSinReady[angle] = true;
        }
        return waveSin[angle];
    };
    for (zz = tmp; zz <= lo; zz++) {
        for (int xx = num; xx <= ok; xx++) {
            // The water heights at the cell's row and the rows before and
            // after it.
            if (waveAmp) {
                two = s_wavePhase + (zz + xx) * m_wavePitch;
                two = reduceWaveAngle(two);
                mate = waterLevel + cachedWaveSin(two) * (waveAmp * m_waterHeight / 100);
                two = s_wavePhase + (zz - 1 + xx) * m_wavePitch;
                two = reduceWaveAngle(two);
                spot = waterLevel + cachedWaveSin(two) * (waveAmp * m_waterHeight / 100);
                two = s_wavePhase + (zz + 1 + xx) * m_wavePitch;
                two = reduceWaveAngle(two);
                yes = waterLevel + cachedWaveSin(two) * (waveAmp * m_waterHeight / 100);
            } else {
                mate = spot = yes = waterLevel;
            }
            C3dGroundCell* cell = &m_cells[xx + zz * m_width];
            C3dGroundCell* tot = &m_cells[xx + 1 + zz * m_width];
            C3dGroundCell* front = &m_cells[xx + (zz + 1) * m_width];
            C3dGroundCell* diag = &m_cells[xx + 1 + (zz + 1) * m_width];

            // Water, where a corner of the cell lies below the surface.
            if (cell->height[0] > mate || cell->height[1] > mate || cell->height[2] > mate || cell->height[3] > mate) {
                one[0].Set((float)(xx - m_width / 2) * m_tileSize, spot, (float)(zz - m_height / 2) * m_tileSize);
                one[1].Set((float)(xx + 1 - m_width / 2) * m_tileSize, mate, (float)(zz - m_height / 2) * m_tileSize);
                one[2].Set((float)(xx - m_width / 2) * m_tileSize, mate, (float)(zz + 1 - m_height / 2) * m_tileSize);
                one[3].Set((float)(xx + 1 - m_width / 2) * m_tileSize, yes, (float)(zz + 1 - m_height / 2) * m_tileSize);
                int i;
                for (i = 0; i < 4; i++) {
                    low.Transform(one[i], *view);
                    if (low.z < CLIP_NEAR)
                        low.z = CLIP_NEAR;
                    cur = 1.0f / low.z;
                    idx[i].sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                    idx[i].sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                    idx[i].sz = cur;
                }
                if ((idx[1].sx - idx[0].sx) * (idx[2].sy - idx[0].sy) < (idx[2].sx - idx[0].sx) * (idx[1].sy - idx[0].sy)) {
                    CBlendTri body;
                    for (i = 0; i < 3; i++) {
                        body.v[i].sx = idx[i].sx;
                        body.v[i].sy = idx[i].sy;
                        body.v[i].rhw = idx[i].sz;
                    }
                    if (cell->height[0] > mate)
                        body.v[0].color = 0xC0FFFFFF;
                    else
                        body.v[0].color = 0xFFFFFFFF;
                    if (cell->height[1] > mate)
                        body.v[1].color = 0xC0FFFFFF;
                    else
                        body.v[1].color = 0xFFFFFFFF;
                    if (cell->height[2] > mate)
                        body.v[2].color = 0xC0FFFFFF;
                    else
                        body.v[2].color = 0xFFFFFFFF;
                    float u = xx % 4;
                    float v = zz % 4;
                    body.v[0].tu = u * 0.25f;
                    body.v[0].tv = v * 0.25f;
                    body.v[1].tu = (u + 1) * 0.25f;
                    body.v[1].tv = v * 0.25f;
                    body.v[2].tu = u * 0.25f;
                    body.v[2].tv = (v + 1) * 0.25f;
                    rc->QueueBlendTri(foe, body);
                }
                if ((idx[3].sx - idx[1].sx) * (idx[2].sy - idx[1].sy) < (idx[2].sx - idx[1].sx) * (idx[3].sy - idx[1].sy)) {
                    CBlendTri body;
                    for (i = 0; i < 3; i++) {
                        body.v[i].sx = idx[i + 1].sx;
                        body.v[i].sy = idx[i + 1].sy;
                        body.v[i].rhw = idx[i + 1].sz;
#if !defined(ARC_FAMILY_2001)
                        body.v[i].tu = cell->m_top.uv[i + 1].u;
                        body.v[i].tv = cell->m_top.uv[i + 1].v;
#endif
                    }
#if defined(ARC_FAMILY_2001)
                    // The 2001 family: this loop does not copy the
                    // cell's top u/v (they are overwritten below anyway).
#endif
                    if (cell->height[1] > mate)
                        body.v[0].color = 0xC0FFFFFF;
                    else
                        body.v[0].color = 0xFFFFFFFF;
                    if (cell->height[2] > mate)
                        body.v[1].color = 0xC0FFFFFF;
                    else
                        body.v[1].color = 0xFFFFFFFF;
                    if (cell->height[3] > mate)
                        body.v[2].color = 0xC0FFFFFF;
                    else
                        body.v[2].color = 0xFFFFFFFF;
                    float u = xx % 4;
                    float v = zz % 4;
                    body.v[0].tu = (u + 1) * 0.25f;
                    body.v[0].tv = v * 0.25f;
                    body.v[1].tu = u * 0.25f;
                    body.v[1].tv = (v + 1) * 0.25f;
                    body.v[2].tu = (u + 1) * 0.25f;
                    body.v[2].tv = (v + 1) * 0.25f;
                    rc->QueueBlendTri(foe, body);
                }
            }

            // The top.
            mine[0].Set((float)(xx - m_width / 2) * m_tileSize, cell->height[0], (float)(zz - m_height / 2) * m_tileSize);
            mine[1].Set((float)(xx + 1 - m_width / 2) * m_tileSize, cell->height[1], (float)(zz - m_height / 2) * m_tileSize);
            mine[2].Set((float)(xx - m_width / 2) * m_tileSize, cell->height[2], (float)(zz + 1 - m_height / 2) * m_tileSize);
            mine[3].Set((float)(xx + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(zz + 1 - m_height / 2) * m_tileSize);
            int i;
            for (i = 0; i < 4; i++) {
                low.Transform(mine[i], *view);
                if (low.z < CLIP_NEAR)
                    low.z = CLIP_NEAR;
                cur = 1.0f / low.z;
                res[i].sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                res[i].sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                res[i].sz = cur;
            }
            // Skip the top when all four corners are off the same screen edge.
            if (res[0].sy < 0 && res[1].sy < 0 && res[2].sy < 0 && res[3].sy < 0)
                goto walls;
            if (res[0].sy > rc->m_height && res[1].sy > rc->m_height && res[2].sy > rc->m_height && res[3].sy > rc->m_height)
                goto walls;
            if (res[0].sx < 0 && res[1].sx < 0 && res[2].sx < 0 && res[3].sx < 0)
                goto walls;
            if (res[0].sx > rc->m_width && res[1].sx > rc->m_width && res[2].sx > rc->m_width && res[3].sx > rc->m_width)
                goto walls;
            if ((res[1].sx - res[0].sx) * (res[2].sy - res[0].sy) < (res[2].sx - res[0].sx) * (res[1].sy - res[0].sy)) {
                if (cell->m_top.tex) {
                    C3dGroundTri* t = &cell->m_tris[0];
                    for (i = 0; i < 3; i++) {
                        t->v[i].sx = res[i].sx;
                        t->v[i].sy = res[i].sy;
                        t->v[i].rhw = res[i].sz;
                    }
                    CTexture*& slot = cell->m_top.tex;
                    if (slot->m_queue)
                        t->next = slot->m_queue;
                    else
                        t->next = NULL;
                    slot->m_queue = (CTriRecord*)t;
                }
                // BUG-GFX-019: use -1 as the "no cursor" sentinel instead of (0, 0).
                if (cursorX >= 0 && cursorZ >= 0 && cursorX == xx && cursorZ == zz) {
                    CFlatTri* mark = new CFlatTri;
                    for (i = 0; i < 3; i++) {
                        mark->v[i].sx = res[i].sx;
                        mark->v[i].sy = res[i].sy;
                        mark->v[i].rhw = res[i].sz;
                        if (i == 1)
                            mark->v[i].color = 0xFFFF0000;
                        else
                            mark->v[i].color = 0xFF0000FF;
                    }
#if defined(ARC_RELEASE_CHINA)
                    // China: the
                    // loop is followed directly by the pick test; this mark is
                    // filled but never queued (the second one below still is).
#else
                    rc->QueueFlatTri(mark);
#endif
                }
                if (pick) {
                    C3dGroundPickInfo* info = new C3dGroundPickInfo;
                    for (i = 0; i < 3; i++) {
                        info->m_v[i].sx = res[i].sx;
                        info->m_v[i].sy = res[i].sy;
                        info->m_v[i].sz = res[i].sz;
                    }
                    info->m_cell.x = xx;
                    info->m_cell.z = zz;
                    pick->Add(info);
                }
            }
            if ((res[3].sx - res[1].sx) * (res[2].sy - res[1].sy) < (res[2].sx - res[1].sx) * (res[3].sy - res[1].sy)) {
                if (cell->m_top.tex) {
                    C3dGroundTri* t = &cell->m_tris[1];
                    t->v[0].sx = res[1].sx;
                    t->v[0].sy = res[1].sy;
                    t->v[0].rhw = res[1].sz;
                    t->v[1].sx = res[3].sx;
                    t->v[1].sy = res[3].sy;
                    t->v[1].rhw = res[3].sz;
                    t->v[2].sx = res[2].sx;
                    t->v[2].sy = res[2].sy;
                    t->v[2].rhw = res[2].sz;
                    CTexture*& slot = cell->m_top.tex;
                    if (slot->m_queue)
                        t->next = slot->m_queue;
                    else
                        t->next = NULL;
                    slot->m_queue = (CTriRecord*)t;
                    if (cursorX >= 0 && cursorZ >= 0 && cursorX == xx && cursorZ == zz) {
                        CFlatTri* mark = new CFlatTri;
                        for (i = 0; i < 3; i++) {
                            mark->v[i].sx = res[i + 1].sx;
                            mark->v[i].sy = res[i + 1].sy;
                            mark->v[i].rhw = res[i + 1].sz;
                            if (i == 0)
                                mark->v[i].color = 0xFFFF0000;
                            else
                                mark->v[i].color = 0xFF0000FF;
                        }
                        rc->QueueFlatTri(mark);
                    }
                }
                if (pick) {
                    C3dGroundPickInfo* info = new C3dGroundPickInfo;
                    info->m_v[0].sx = res[1].sx;
                    info->m_v[0].sy = res[1].sy;
                    info->m_v[0].sz = res[1].sz;
                    info->m_v[1].sx = res[3].sx;
                    info->m_v[1].sy = res[3].sy;
                    info->m_v[1].sz = res[3].sz;
                    info->m_v[2].sx = res[2].sx;
                    info->m_v[2].sy = res[2].sy;
                    info->m_v[2].sz = res[2].sz;
                    info->m_cell.x = xx;
                    info->m_cell.z = zz;
                    pick->Add(info);
                }
            }
walls:

            // The wall on the z + 1 side, where the next row's edge differs.
            if (zz < m_height - 1 && (cell->height[2] != front->height[0] || cell->height[3] != front->height[1])) {
                mine[0].Set((float)(xx - m_width / 2) * m_tileSize, cell->height[2], (float)(zz + 1 - m_height / 2) * m_tileSize);
                mine[1].Set((float)(xx + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(zz + 1 - m_height / 2) * m_tileSize);
                mine[2].Set((float)(xx - m_width / 2) * m_tileSize, front->height[0], (float)(zz + 1 - m_height / 2) * m_tileSize);
                mine[3].Set((float)(xx + 1 - m_width / 2) * m_tileSize, front->height[1], (float)(zz + 1 - m_height / 2) * m_tileSize);
                int i;
                for (i = 0; i < 4; i++) {
                    low.Transform(mine[i], *view);
                    if (low.z < CLIP_NEAR)
                        low.z = CLIP_NEAR;
                    cur = 1.0f / low.z;
                    res[i].sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                    res[i].sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                    res[i].sz = cur;
                }
                if (!cell->m_front.tex)
                    goto side_wall;
                if (res[0].sy < 0 && res[1].sy < 0 && res[2].sy < 0 && res[3].sy < 0)
                    goto side_wall;
                if (res[0].sy > rc->m_height && res[1].sy > rc->m_height && res[2].sy > rc->m_height && res[3].sy > rc->m_height)
                    goto side_wall;
                if (res[0].sx < 0 && res[1].sx < 0 && res[2].sx < 0 && res[3].sx < 0)
                    goto side_wall;
                if (res[0].sx > rc->m_width && res[1].sx > rc->m_width && res[2].sx > rc->m_width && res[3].sx > rc->m_width)
                    goto side_wall;
                if ((res[1].sx - res[0].sx) * (res[2].sy - res[0].sy) < (res[2].sx - res[0].sx) * (res[1].sy - res[0].sy)) {
                    C3dGroundTri* t = &cell->m_tris[2];
                    for (i = 0; i < 3; i++) {
                        t->v[i].sx = res[i].sx;
                        t->v[i].sy = res[i].sy;
                        t->v[i].rhw = res[i].sz;
                    }
                    CTexture*& slot = cell->m_front.tex;
                    if (slot->m_queue)
                        t->next = slot->m_queue;
                    else
                        t->next = NULL;
                    slot->m_queue = (CTriRecord*)t;
                }
                if ((res[3].sx - res[1].sx) * (res[2].sy - res[1].sy) < (res[2].sx - res[1].sx) * (res[3].sy - res[1].sy)) {
                    C3dGroundTri* t = &cell->m_tris[3];
                    for (i = 0; i < 3; i++) {
                        t->v[i].sx = res[i + 1].sx;
                        t->v[i].sy = res[i + 1].sy;
                        t->v[i].rhw = res[i + 1].sz;
                    }
                    CTexture*& slot = cell->m_front.tex;
                    if (slot->m_queue)
                        t->next = slot->m_queue;
                    else
                        t->next = NULL;
                    slot->m_queue = (CTriRecord*)t;
                }
            }
            side_wall:

            // The wall on the x + 1 side, where the next column's edge
            // differs.
            if (xx < m_width - 1 && (cell->height[1] != tot->height[0] || cell->height[3] != tot->height[2])) {
                mine[0].Set((float)(xx + 1 - m_width / 2) * m_tileSize, cell->height[3], (float)(zz + 1 - m_height / 2) * m_tileSize);
                mine[1].Set((float)(xx + 1 - m_width / 2) * m_tileSize, cell->height[1], (float)(zz - m_height / 2) * m_tileSize);
                mine[2].Set((float)(xx + 1 - m_width / 2) * m_tileSize, tot->height[2], (float)(zz + 1 - m_height / 2) * m_tileSize);
                mine[3].Set((float)(xx + 1 - m_width / 2) * m_tileSize, tot->height[0], (float)(zz - m_height / 2) * m_tileSize);
                int i;
                for (i = 0; i < 4; i++) {
                    low.Transform(mine[i], *view);
                    if (low.z < CLIP_NEAR)
                        low.z = CLIP_NEAR;
                    cur = 1.0f / low.z;
                    res[i].sx = low.x * cur * rc->m_projScaleX + rc->m_centerX;
                    res[i].sy = low.y * cur * rc->m_proj08 + rc->m_centerY;
                    res[i].sz = cur;
                }
                if (!cell->m_side.tex)
                    continue;
                if (res[0].sy < 0 && res[1].sy < 0 && res[2].sy < 0 && res[3].sy < 0)
                    continue;
                if (res[0].sy > rc->m_height && res[1].sy > rc->m_height && res[2].sy > rc->m_height && res[3].sy > rc->m_height)
                    continue;
                if (res[0].sx < 0 && res[1].sx < 0 && res[2].sx < 0 && res[3].sx < 0)
                    continue;
                if (res[0].sx > rc->m_width && res[1].sx > rc->m_width && res[2].sx > rc->m_width && res[3].sx > rc->m_width)
                    continue;
                if ((res[1].sx - res[0].sx) * (res[2].sy - res[0].sy) < (res[2].sx - res[0].sx) * (res[1].sy - res[0].sy)) {
                    C3dGroundTri* t = &cell->m_tris[4];
                    for (i = 0; i < 3; i++) {
                        t->v[i].sx = res[i].sx;
                        t->v[i].sy = res[i].sy;
                        t->v[i].rhw = res[i].sz;
                    }
                    CTexture*& slot = cell->m_side.tex;
                    if (slot->m_queue)
                        t->next = slot->m_queue;
                    else
                        t->next = NULL;
                    slot->m_queue = (CTriRecord*)t;
                }
                if ((res[3].sx - res[1].sx) * (res[2].sy - res[1].sy) < (res[2].sx - res[1].sx) * (res[3].sy - res[1].sy)) {
                    C3dGroundTri* t = &cell->m_tris[5];
                    for (i = 0; i < 3; i++) {
                        t->v[i].sx = res[i + 1].sx;
                        t->v[i].sy = res[i + 1].sy;
                        t->v[i].rhw = res[i + 1].sz;
                    }
                    CTexture*& slot = cell->m_side.tex;
                    if (slot->m_queue)
                        t->next = slot->m_queue;
                    else
                        t->next = NULL;
                    slot->m_queue = (CTriRecord*)t;
                }
            }
        }
    }
}

// --------------------------------------------------------------------
// C3dAttr

C3dAttrCell::C3dAttrCell()
{
}

IMPLEMENT_RESOURCE(C3dAttr, "gat", ".\\")

C3dAttr::C3dAttr()
{
    m_cells = 0;
    m_width = 0;
    m_height = 0;
    m_cellSize = 5;
}

C3dAttr::~C3dAttr()
{
    Free();
}

void C3dAttr::Alloc(int w, int h)
{
    Free();
    m_cells = new C3dAttrCell[w * h];
    m_width = w;
    m_height = h;
}

void C3dAttr::Free()
{
    if (m_cells) {
        delete[] m_cells;
        m_cells = 0;
    }
    m_width = 0;
    m_height = 0;
}

bool C3dAttr::Load(const char* name)
{
    CDataFile one;
    CMemFile foe;
    one.Open(name, 0);
    foe.Load(&one);
    one.Close();

    char heal[5] = "GRAT";
    char chr[5];
    foe.Read(chr, 4);
    chr[4] = 0;
    if (strcmp(chr, heal)) {
        // "This GAT file is from an old version that Block Attr does not
        // support. Convert it with the new RPGSTUDIO."
        ShowError("Block Attr \xc0\xcc \xc1\xf6\xbf\xf8\xb5\xc7\xc1\xf6 \xbe\xca\xb4\xc2 \xbf\xbe\xb9\xf6\xc1\xaf\xc0\xc7 GAT \xc6\xc4\xc0\xcf\xc0\xd4\xb4\xcf\xb4\xd9. \xbb\xf5 \xb9\xf6\xc1\xaf\xc0\xc7 RPGSTUDIO \xbf\xa1\xbc\xad \xb1\xb3\xc1\xa4\xc7\xcf\xbc\xbc\xbf\xe4");
        return false;
    }
    {
        // The version bytes live only in this block: the 2001 family (/O2) keeps
        // `k` in the stack slot of the dead `name` argument,
        // which it does only when k's scope ends here.
        // The /Od releases build the same either way.
        BYTE k, min;
        foe.Read(&k, 1);
        foe.Read(&min, 1);
        if (k != 1 || min > 2) {
            ShowError("C3dAttr::Unsupported Version");
            return true;    // success without a grid (resource-formats.md, GAT)
        }
    }
    int w, h;
    foe.Read(&w, 4);
    foe.Read(&h, 4);
    Alloc(w, h);
    foe.Read(m_cells, w * sizeof(C3dAttrCell) * h);
    foe.Free();
    return true;
}

int C3dAttr::GetCellType(float x, float z)
{
    float size = (float)m_cellSize;
    int idx = (int)((m_width * size / 2 + x) / size);
    int cz = (int)((m_height * size / 2 + z) / size);
    if (idx < 0 || cz < 0 || idx >= m_width || cz >= m_height)
        return 0;
    return GetCell(idx, cz)->type;
}

float C3dAttr::GetHeight(float x, float z)
{
    float k = (float)m_cellSize;
    int cx = (int)((m_width * k / 2 + x) / k);
    int cz = (int)((m_height * k / 2 + z) / k);
    if (cx < 0 || cz < 0 || cx >= m_width || cz >= m_height)
        return 0;
    C3dAttrCell* num = GetCell(cx, cz);
    float dx = m_width * k / 2 + x - cx * k;
    float dz = m_height * k / 2 + z - cz * k;
    float a = (num->height[2] - num->height[0]) * dz / k + num->height[0];
    float b;
    return ((b = (num->height[3] - num->height[1]) * dz / k + num->height[1]) - a) * dx / k + a;
}

// --------------------------------------------------------------------
// C3dWorldRes

IMPLEMENT_RESOURCE(C3dWorldRes, "rsw", ".\\")

C3dWorldRes::C3dWorldRes()
{
}

C3dWorldRes::~C3dWorldRes()
{
    Unload();
}

void C3dWorldRes::Unload()
{
    std::list<CRswModel*>::iterator it1 = m_models.begin();
    while (it1 != m_models.end()) {
        delete *it1;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it1 = 0;
#endif
        it1++;
    }
    m_models.erase(m_models.begin(), m_models.end());
    std::list<CRswActor*>::iterator it2 = m_actors.begin();
    while (it2 != m_actors.end()) {
        delete *it2;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it2 = 0;
#endif
        it2++;
    }
    m_actors.erase(m_actors.begin(), m_actors.end());
    std::list<CRswEnemy*>::iterator it3 = m_enemies.begin();
    while (it3 != m_enemies.end()) {
        delete *it3;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it3 = 0;
#endif
        it3++;
    }
    m_enemies.erase(m_enemies.begin(), m_enemies.end());
    std::list<CRswEmitter*>::iterator it4 = m_emitters.begin();
    while (it4 != m_emitters.end()) {
        delete *it4;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it4 = 0;
#endif
        it4++;
    }
    m_emitters.erase(m_emitters.begin(), m_emitters.end());
    std::list<CRswSound*>::iterator it5 = m_sounds.begin();
    while (it5 != m_sounds.end()) {
        delete *it5;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it5 = 0;
#endif
        it5++;
    }
    m_sounds.erase(m_sounds.begin(), m_sounds.end());
    std::list<CRswObject*>::iterator tmp = m_3dModels.begin();
    while (tmp != m_3dModels.end()) {
        delete *tmp;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *tmp = 0;
#endif
        tmp++;
    }
    m_3dModels.erase(m_3dModels.begin(), m_3dModels.end());
    tmp = m_3dEnemies.begin();
    while (tmp != m_3dEnemies.end()) {
        delete *tmp;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *tmp = 0;
#endif
        tmp++;
    }
    m_3dEnemies.erase(m_3dEnemies.begin(), m_3dEnemies.end());
}

bool C3dWorldRes::Load(const char* name)
{
    CDataFile tmp;
    CMemFile ret;
    tmp.Open(name, 0);
    ret.Load(&tmp);
    tmp.Close();

    char num[5] = "GRSW";
    char res[5];
    ret.Read(res, 4);
    res[4] = 0;
    if (strcmp(res, num)) {
        ShowError("Invalid Format");
        return false;
    }
    BYTE maj, min;
    ret.Read(&maj, 1);
    ret.Read(&min, 1);
    if (maj != 1 || min > 6) {
        ShowError("C3dWorldRes :: Unsupported Version");
        return false;
    }

    char buf[40];
    ret.Read(buf, 0x28);           // the .ini name, not used
    ret.Read(buf, 0x28);
    m_gnd = std::string(buf);
    if (min >= 4) {
        ret.Read(buf, 0x28);
        m_gat = std::string(buf);
    }
    ret.Read(buf, 0x28);
    m_scr = std::string(buf);
#if defined(ARC_RELEASE_CHINA)
    // China copies the script name into s_scrName (file scope, see the top of this file).
    memcpy(s_scrName, buf, 0x28);
#endif
    if (min >= 3)
        ret.Read(&m_waterLevel, 4);
    if (min >= 5) {
        ret.Read(&m_lightLong, 4);
        ret.Read(&m_lightLat, 4);
        ret.Read(&m_diffuse, 0xc);
        ret.Read(&m_ambient, 0xc);
    } else {
        m_lightLat = 45;
        m_lightLong = 45;
        m_diffuse.Set(1.0f, 1.0f, 1.0f);
        m_ambient.Set(0.3f, 0.3f, 0.3f);
    }
    CMatrix mat;
    mat.SetRotationX(DegToRad((float)m_lightLat));
    mat.RotateY(DegToRad((float)m_lightLong));
    m_lightDir.Transform(CVector(0, 1.0f, 0), mat);
    if (min >= 6) {
        ret.Read(&m_minZ, 4);
        ret.Read(&m_maxZ, 4);
        ret.Read(&m_minX, 4);
        ret.Read(&m_maxX, 4);
    } else {
        m_minZ = -500;
        m_maxZ = 500;
        m_minX = -500;
        m_maxX = 500;
    }

    int count;
    ret.Read(&count, 4);
    for (int slot = 0; slot < count; slot++) {
        int type;
        ret.Read(&type, 4);
        switch (type) {
        case 1: {
            int prev, state;
            float speed;
            if (min >= 3) {
                ret.Read(buf, 0x28);
                ret.Read(&prev, 4);
                ret.Read(&speed, 4);
                ret.Read(&state, 4);
            } else {
                prev = 0;
                speed = 1.0f;
                state = 0;
            }
            if (speed > 100.0f || speed <= 0)
                speed = 1.0f;
            CRswModelRecord rec;
            ret.Read(&rec, sizeof(rec));
            CRswModel* model = new CRswModel;
            strcpy(model->m_name, buf);
            strcpy(model->m_file, rec.m_file);
            strcpy(model->m_node, rec.m_node);
            model->m_animSpeed = speed;
            model->m_animType = prev;
            model->m_blockType = state;
            model->m_pos = rec.m_pos;
            model->m_rot = rec.m_rot;
            model->m_scale = rec.m_scale;
            m_models.push_back(model);
            break;
        }
        case 2: {
            CRswActor* actor = new CRswActor;
            ret.Read(actor, sizeof(CRswActor));
            m_actors.push_back(actor);
            break;
        }
        case 3: {
            CRswEnemy* enemy = new CRswEnemy;
            ret.Read(enemy, sizeof(CRswEnemy));
            m_enemies.push_back(enemy);
            break;
        }
        case 4: {
            CRswEmitter* emitter = new CRswEmitter;
            ret.Read(emitter, sizeof(CRswEmitter));
            m_emitters.push_back(emitter);
            break;
        }
        case 5: {
            CRswSound* sound = new CRswSound;
            ret.Read(sound, sizeof(CRswSound));
            m_sounds.push_back(sound);
            break;
        }
        case 6: {
            CRswObject* obj = new CRswObject;
            ret.Read(obj, sizeof(CRswObject));
            m_3dEnemies.push_back(obj);
            break;
        }
        case 7: {
            CRswObject* obj = new CRswObject;
            ret.Read(obj, sizeof(CRswObject));
            m_3dModels.push_back(obj);
            break;
        }
        default: {
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // The 2001 family too: neither 3DGROUND.txt nor ",Offset:" is in it,
            // "not implemented type : %d" is.
            // China is the same (no 3DGROUND.txt string).
            // RotP has neither 3DGROUND.txt nor ",Offset:".
            // Just ShowErrorF, then break (no ofstream).
            ShowErrorF("not implemented type : %d", type);
#else
            {
                std::ofstream log("3DGROUND.txt", std::ios::out | std::ios::app);
                log << name << ",Offset:" << ret.Seek(0, 1) << std::endl;
            }
            ShowErrorF("not implemented type : %d", type);
#endif
            break;
        }
        }
    }
    ret.Free();
    return true;
}

// --------------------------------------------------------------------
// The ground pick

C3dGroundPickInfo::C3dGroundPickInfo()
{
}

int C3dGroundPickInfo::GetNearestCorner(CPoint2 p)
{
    CPoint2 q;
    q.Set(m_v[0].sx, m_v[0].sy);
    float d0 = DistanceSq2D(q, p);
    q.Set(m_v[1].sx, m_v[1].sy);
    float d1 = DistanceSq2D(q, p);
    q.Set(m_v[2].sx, m_v[2].sy);
    float d2 = DistanceSq2D(q, p);
    switch (m_half) {
    case 0:
        if (d0 < d1) {
            if (d0 < d2)
                return 0;
            return 2;
        }
        if (d1 < d2)
            return 1;
        return 2;
    case 1:
        if (d0 < d1) {
            if (d0 < d2)
                return 1;
            return 2;
        }
        if (d1 < d2)
            return 3;
        return 2;
    }
    return 4;
}

int C3dGroundPickInfo::GetNearestEdge(CPoint2 p)
{
    CPoint2 q;
    if (m_half == 0) {
        q.Set(m_v[1].sx, m_v[1].sy);
        float d1 = DistanceSq2D(q, p);
        q.Set(m_v[2].sx, m_v[2].sy);
        float d2 = DistanceSq2D(q, p);
        if (d1 < d2)
            return 0;
        return 1;
    } else {
        q.Set(m_v[0].sx, m_v[0].sy);
        float d0 = DistanceSq2D(q, p);
        q.Set(m_v[2].sx, m_v[2].sy);
        float d2 = DistanceSq2D(q, p);
        if (d0 < d2)
            return 2;
    }
    return 3;
}

int C3dGroundPickInfo::Contains(float x, float y)
{
    if (PointLeftOfEdge(m_v[0].sx, m_v[0].sy, m_v[1].sx, m_v[1].sy, x, y)
        && PointLeftOfEdge(m_v[1].sx, m_v[1].sy, m_v[2].sx, m_v[2].sy, x, y)
        && PointLeftOfEdge(m_v[2].sx, m_v[2].sy, m_v[0].sx, m_v[0].sy, x, y))
        return 1;
    return 0;
}

CGroundPick::CGroundPick()
{
}

CGroundPick::~CGroundPick()
{
    Clear();
}

void CGroundPick::Add(C3dGroundPickInfo* info)
{
    m_list.push_back(info);
}

C3dGroundPickInfo* CGroundPick::Pick(CScreenPoint p)
{
    C3dGroundPickInfo* best = 0;
    float zone = 0;
    std::list<C3dGroundPickInfo*>::iterator idx = m_list.begin();
    while (idx != m_list.end()) {
        C3dGroundPickInfo* info = *idx;
        if (info->Contains(p.m_x, p.m_y)) {
            float z = info->m_v[0].sz + info->m_v[1].sz + info->m_v[2].sz;
            if (z > zone) {
                zone = z;
                best = info;
            }
        }
        idx++;
    }
    return best;
}

void CGroundPick::Clear()
{
    std::list<C3dGroundPickInfo*>::iterator it = m_list.begin();
    while (it != m_list.end()) {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family has one body for this loop and
        // CPickList::Clear (no store); the CGroundPick::Clear call
        // sites call it.
        *it = 0;
#endif
        it++;
    }
    m_list.erase(m_list.begin(), m_list.end());
}
