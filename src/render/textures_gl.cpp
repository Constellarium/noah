#include "Common.h"
#include "App.h"
#include "DataFile.h"
#include "Device.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "Sprite.h"
#include "DispBmp.h"
#include "BitmapRes.h"
#include "RC.h"
#include "Actor3d.h"
#include "render3d_gl.h"
#include <map>
#include "render/gl_loader.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "platform/edition.h"
#include <strings.h>

CTextureMgr    g_textures;
extern DWORD g_staleTime;
CTgaTextureMgr g_tgaTextures;
CDispBmp       g_dispBmp;

namespace noah::gl {

GLuint uploadRGBA(const uint8_t* rgba, int w, int h, bool linear = true, bool repeat = false) {
    if (!rgba || w <= 0 || h <= 0) return 0;
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glBindTexture(GL_TEXTURE_2D, 0);
    return tex;
}

void deleteTexture(GLuint tex) {
    if (tex) glDeleteTextures(1, &tex);
}

void drawFullscreenTexture(GLuint tex, int texW, int texH);

} // namespace noah::gl

static inline GLuint ptrToGL(IDirect3DTexture2* p) {
    return static_cast<GLuint>(reinterpret_cast<uintptr_t>(p));
}
static inline IDirect3DTexture2* glToPtr(GLuint t) {
    return reinterpret_cast<IDirect3DTexture2*>(static_cast<uintptr_t>(t));
}

// Jewel Case, Limited Edition and China keep the Korean folder names.
// NOAH is built from the Japan DVD code, which asks for the romanised ones.
static std::string koreanFolderName(const char* name) {
    if (noah::edition() != noah::Edition::Korean && !noah::editionChina())
        return name;
    static const struct { const char* roman; const char* korean; } folders[] = {
        {"middle_hingagu\\", "\xc1\xdf\xbb\xea\xc3\xfe\xc1\xfd\xbe\xc8\xb0\xa1\xb1\xb8\\"},
        {"naarsirizzfu\\", "\xb3\xaa\xc6\xc8\xbd\xc3\xb8\xae\xc1\xee\xc7\xb3\\"},
        {"high_hingagu\\", "\xb0\xed\xb1\xde\xc1\xfd\xbe\xc8\xb0\xa1\xb1\xb8\\"},
        {"_dtl_dtl_1\\", "\xb2\xde\xc6\xb2\xb2\xde\xc6\xb2_1\\"},
        {"_dtl_dtl_4\\", "\xb2\xde\xc6\xb2\xb2\xde\xc6\xb2_4\\"},
        {"_dtl_dtl_8\\", "\xb2\xde\xc6\xb2\xb2\xde\xc6\xb2_8\\"},
        {"ragnie_hin\\", "\xb6\xf3\xb1\xd7\xb4\xcf\xc1\xfd\xbe\xc8\\"},
        {"kongkk_hin\\", "\xb0\xf8\xc8\xad\xb1\xb9\xc1\xfd\xbe\xc8\\"},
        {"snripozz\\", "\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\"},
        {"spsumovn\\", "\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\"},
        {"kidm_hin\\", "\xbf\xd5\xb1\xb9\xc1\xfd\xbe\xc8\\"},
        {"jekk_hin\\", "\xc1\xa6\xb1\xb9\xc1\xfd\xbe\xc8\\"},
        {"_arkeden\\", "\xb9\xe6\xc1\xd6\xbf\xa1\xb5\xa7\\"},
        {"japdahan\\", "\xc0\xe2\xb4\xd9\xc7\xd1\xb0\xcd\\"},
        {"cityfu\\", "\xb5\xb5\xbd\xc3\xc7\xb3\\"},
        {"dowtfu\\", "\xb5\xbf\xb9\xb0\xc7\xb3\\"},
        {"sikofu\\", "\xbd\xc3\xb0\xf1\xc7\xb3\\"},
        {"rggofu\\", "\xc1\xbe\xb1\xb3\xc7\xb3\\"},
        {"mirefu\\", "\xb9\xcc\xb7\xa1\xc7\xb3\\"},
        {"monstr\\", "\xb8\xf3\xbd\xba\xc5\xcd\\"},
        {"unwtbr\\", "\xb1\xab\xb9\xb0\xc7\xfc\\"},
        {"ingnbr\\", "\xc0\xce\xb0\xa3\xc7\xfc\\"},
        {"move_4\\", "\xc0\xcc\xb5\xbf_4\\"},
        {"move_8\\", "\xc0\xcc\xb5\xbf_8\\"},
        {"suport\\", "\xc1\xb6\xbf\xac\xb1\xde\\"},
        {"juyeon\\", "\xc1\xd6\xbf\xac\xb1\xde\\"},
        {"basebr\\", "\xb1\xe2\xba\xbb\xc7\xfc\\"},
        {"spsuhy\\", "\xc6\xaf\xbc\xf6\xc7\xfc\\"},
        {"kongkk\\", "\xb0\xf8\xc8\xad\xb1\xb9\\"},
        {"visual\\", "\xba\xf1\xc1\xd6\xbe\xf3\\"},
        {"bahara\\", "\xb9\xd9\xc7\xcf\xb6\xf3\\"},
        {"charic\\", "\xc4\xb3\xb8\xaf\xc5\xcd\\"},
        {"koyo\\", "\xb0\xf8\xbf\xeb\\"},
        {"jutu\\", "\xc0\xfc\xc5\xf5\\"},
        {"fild\\", "\xc7\xca\xb5\xe5\\"},
        {"sofm\\", "\xbc\xd2\xc7\xb0\\"},
        {"kidm\\", "\xbf\xd5\xb1\xb9\\"},
        {"wate\\", "\xbf\xf6\xc5\xcd\\"},
        {"imsi\\", "\xc0\xd3\xbd\xc3\\"},
        {"jekk\\", "\xc1\xa6\xb1\xb9\\"},
        {"wood\\", "\xb3\xaa\xb9\xab\\"},
    };
    for (const auto& folder : folders) {
        size_t n = strlen(folder.roman);
        if (strncasecmp(name, folder.roman, n) == 0)
            return std::string(folder.korean) + (name + n);
    }
    return name;
}

static bool openTextureFile(CDataFile& f, const char* name) {
    if (!name || !*name) return false;
    std::string mapped = koreanFolderName(name);
    name = mapped.c_str();
    SetCurrentDir(g_texturePath);
    if (f.Open(name, 0)) return true;
    std::string withData = std::string("data\\texture\\") + name;
    SetCurrentDir("");
    if (f.Open(withData.c_str(), 0)) return true;
    if (f.Open(name, 0)) return true;
    std::string withPrefix = std::string("texture\\") + name;
    if (f.Open(withPrefix.c_str(), 0)) return true;
    return false;
}

// --- CTexture ---
CTexture::CTexture() {
    m_surface = nullptr;
    m_tmpSurface = nullptr;
    m_texture = nullptr;
    std::memset(m_data0C, 0, sizeof(m_data0C));
    std::memset(&m_ddsd, 0, sizeof(m_ddsd));
    m_width = 0;
    m_height = 0;
    m_bpp = 32;
    m_lastUse = 0;
    m_transparent = 0;
    m_alpha = 0;
    m_keep = 0;
    m_queue = nullptr;
    m_lockCount = 0;
}

CTexture::~CTexture() {
    noah::gl::deleteTexture(ptrToGL(m_texture));
    m_texture = nullptr;
}

HRESULT CTexture::CreateSurfaces() { return S_OK; }
HRESULT CTexture::CreateAlphaSurfaces() { return S_OK; }

HRESULT CTexture::FromRGBA(DWORD* pixels, DWORD w, DWORD h) {
    if (!pixels || w == 0 || h == 0) return E_FAIL;
    noah::gl::deleteTexture(ptrToGL(m_texture));
    m_texture = nullptr;

    // Input DWORDs are laid out as R, G, B, A from high byte down (0xRRGGBBAA).
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4);
    for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        DWORD p = pixels[i];
        rgba[i * 4 + 0] = static_cast<uint8_t>((p >> 24) & 0xFF);
        rgba[i * 4 + 1] = static_cast<uint8_t>((p >> 16) & 0xFF);
        rgba[i * 4 + 2] = static_cast<uint8_t>((p >> 8) & 0xFF);
        rgba[i * 4 + 3] = static_cast<uint8_t>(p & 0xFF);
    }

    m_width = w;
    m_height = h;
    m_bpp = 32;
    m_alpha = 1;
    m_transparent = 0;
    m_texture = glToPtr(noah::gl::uploadRGBA(rgba.data(), static_cast<int>(w), static_cast<int>(h), true, true));
    return m_texture ? S_OK : E_FAIL;
}

HRESULT CTexture::LoadTexture(const char* name) {
    CDataFile f;
    if (!openTextureFile(f, name)) return E_FAIL;
    int sz = f.Size();
    if (sz < 54) { f.Close(); return E_FAIL; }
    std::vector<uint8_t> buf(static_cast<size_t>(sz));
    f.Read(buf.data(), sz);
    f.Close();

    if (buf[0] != 'B' || buf[1] != 'M') return E_FAIL;
    uint32_t dataOff = *reinterpret_cast<const uint32_t*>(&buf[10]);
    int32_t  w       = *reinterpret_cast<const int32_t*>(&buf[18]);
    int32_t  h       = *reinterpret_cast<const int32_t*>(&buf[22]);
    uint16_t bpp     = *reinterpret_cast<const uint16_t*>(&buf[28]);
    uint32_t comp    = *reinterpret_cast<const uint32_t*>(&buf[30]);
    if (w <= 0 || h == 0 || comp != 0) return E_FAIL;

    bool topDown = (h < 0);
    int absH = topDown ? -h : h;
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * absH * 4, 255);
    int hasKey = 0;

    if (bpp == 24) {
        size_t stride = ((static_cast<size_t>(w) * 3) + 3) & ~size_t(3);
        for (int y = 0; y < absH; ++y) {
            int srcY = topDown ? y : (absH - 1 - y);
            size_t rowOff = dataOff + static_cast<size_t>(srcY) * stride;
            if (rowOff + static_cast<size_t>(w) * 3 > buf.size()) break;
            for (int x = 0; x < w; ++x) {
                uint8_t b = buf[rowOff + x * 3 + 0];
                uint8_t g = buf[rowOff + x * 3 + 1];
                uint8_t r = buf[rowOff + x * 3 + 2];
                size_t dst = (static_cast<size_t>(y) * w + x) * 4;
                rgba[dst + 0] = r;
                rgba[dst + 1] = g;
                rgba[dst + 2] = b;
                if (r >= 254 && g <= 3 && b >= 254) {
                    rgba[dst + 3] = 0;
                    hasKey = 1;
                } else {
                    rgba[dst + 3] = 255;
                }
            }
        }
    } else if (bpp == 8) {
        uint32_t dibSize = *reinterpret_cast<const uint32_t*>(&buf[14]);
        size_t palOff = 14 + dibSize;
        size_t stride = (static_cast<size_t>(w) + 3) & ~size_t(3);
        for (int y = 0; y < absH; ++y) {
            int srcY = topDown ? y : (absH - 1 - y);
            size_t rowOff = dataOff + static_cast<size_t>(srcY) * stride;
            if (rowOff + static_cast<size_t>(w) > buf.size()) break;
            for (int x = 0; x < w; ++x) {
                uint8_t idx = buf[rowOff + x];
                size_t po = palOff + static_cast<size_t>(idx) * 4;
                uint8_t b = (po + 2 < buf.size()) ? buf[po + 0] : 0;
                uint8_t g = (po + 2 < buf.size()) ? buf[po + 1] : 0;
                uint8_t r = (po + 2 < buf.size()) ? buf[po + 2] : 0;
                size_t dst = (static_cast<size_t>(y) * w + x) * 4;
                rgba[dst + 0] = r;
                rgba[dst + 1] = g;
                rgba[dst + 2] = b;
                if (r >= 254 && g <= 3 && b >= 254) {
                    rgba[dst + 3] = 0;
                    hasKey = 1;
                } else {
                    rgba[dst + 3] = 255;
                }
            }
        }
    } else {
        return E_FAIL;
    }

    noah::gl::deleteTexture(ptrToGL(m_texture));
    m_texture = nullptr;
    m_name = name ? name : "";
    m_width = static_cast<DWORD>(w);
    m_height = static_cast<DWORD>(absH);
    m_bpp = 32;
    m_transparent = hasKey;
    m_alpha = 0;
    m_texture = glToPtr(noah::gl::uploadRGBA(rgba.data(), w, absH, true, true));
    return m_texture ? S_OK : E_FAIL;
}

HRESULT CTexture::LoadTGA(const char* name) {
    CDataFile f;
    if (!openTextureFile(f, name)) return E_FAIL;
    int sz = f.Size();
    if (sz < 18) { f.Close(); return E_FAIL; }
    std::vector<uint8_t> buf(static_cast<size_t>(sz));
    f.Read(buf.data(), sz);
    f.Close();

    uint8_t  idLen   = buf[0];
    uint8_t  imgType = buf[2];
    uint16_t w       = static_cast<uint16_t>(buf[12] | (buf[13] << 8));
    uint16_t h       = static_cast<uint16_t>(buf[14] | (buf[15] << 8));
    uint8_t  bpp     = buf[16];
    uint8_t  desc    = buf[17];
    if (w == 0 || h == 0 || (bpp != 24 && bpp != 32)) return E_FAIL;

    size_t pos = 18 + idLen;
    size_t bytesPerPx = bpp / 8;
    size_t totalPx = static_cast<size_t>(w) * h;
    std::vector<uint8_t> raw(totalPx * 4, 255);

    if (imgType == 2) { // uncompressed true-color
        for (size_t i = 0; i < totalPx && pos + bytesPerPx <= buf.size(); ++i) {
            raw[i * 4 + 2] = buf[pos + 0];
            raw[i * 4 + 1] = buf[pos + 1];
            raw[i * 4 + 0] = buf[pos + 2];
            raw[i * 4 + 3] = (bpp == 32) ? buf[pos + 3] : 255;
            pos += bytesPerPx;
        }
    } else if (imgType == 10) { // RLE true-color
        size_t i = 0;
        while (i < totalPx && pos < buf.size()) {
            uint8_t hdr = buf[pos++];
            size_t count = (hdr & 0x7F) + 1;
            if (hdr & 0x80) {
                if (pos + bytesPerPx > buf.size()) break;
                uint8_t b = buf[pos + 0], g = buf[pos + 1], r = buf[pos + 2];
                uint8_t a = (bpp == 32) ? buf[pos + 3] : 255;
                pos += bytesPerPx;
                for (size_t k = 0; k < count && i < totalPx; ++k, ++i) {
                    raw[i * 4 + 0] = r; raw[i * 4 + 1] = g; raw[i * 4 + 2] = b; raw[i * 4 + 3] = a;
                }
            } else {
                for (size_t k = 0; k < count && i < totalPx && pos + bytesPerPx <= buf.size(); ++k, ++i) {
                    raw[i * 4 + 2] = buf[pos + 0];
                    raw[i * 4 + 1] = buf[pos + 1];
                    raw[i * 4 + 0] = buf[pos + 2];
                    raw[i * 4 + 3] = (bpp == 32) ? buf[pos + 3] : 255;
                    pos += bytesPerPx;
                }
            }
        }
    } else {
        return E_FAIL;
    }

    // Original CTexture::LoadTGA uploads TGA rows verbatim (no vertical flip)
    // and CRC::DrawTexture maps v=1 to rect->top and v=0 to rect->bottom.
    (void)desc;
    noah::gl::deleteTexture(ptrToGL(m_texture));
    m_texture = nullptr;
    m_name = name ? name : "";
    m_width = w;
    m_height = h;
    m_bpp = 32;
    m_alpha = (bpp == 32) ? 1 : 0;
    m_transparent = 0;
    m_texture = glToPtr(noah::gl::uploadRGBA(raw.data(), w, h, true, true));
    return m_texture ? S_OK : E_FAIL;
}

// --- CTextureMgr ---
CTextureMgr::CTextureMgr() : m_bytes(0) {}
CTextureMgr::~CTextureMgr() { DeleteAll(); }

CTexture* CTextureMgr::Get(std::string name, int list) {
    CTextureList& lst = (list == 0) ? m_list0 : m_list1;
    for (auto& e : lst) {
        if (strcmpi(e.name.c_str(), name.c_str()) == 0) {
            if (list == 0 && e.texture) e.texture->m_lastUse = timeGetTime();
            return e.texture;
        }
    }
    return nullptr;
}

int CTextureMgr::Load(const char* name, int list) {
    if (!name) return 0;
    if (Get(name, list)) return 1;
    auto* tex = new CTexture();
    if (FAILED(tex->LoadTexture(name))) {
        delete tex;
        return 0;
    }
    tex->m_lastUse = timeGetTime();
    CTextureEntry entry{name, tex};
    if (list == 0) m_list0.push_back(entry);
    else m_list1.push_back(entry);
    m_bytes += tex->m_width * tex->m_height * 4;
    return 1;
}

CTexture* CTextureMgr::GetOrLoad(const char* name, int list) {
    if (!name) return nullptr;
    CTexture* existing = Get(name, list);
    if (existing) return existing;
    Load(name, list);
    return Get(name, list);
}

void CTextureMgr::Lock(CTexture* tex) { if (tex) tex->m_lockCount++; }
void CTextureMgr::Unlock(CTexture* tex) { if (tex && tex->m_lockCount > 0) tex->m_lockCount--; }

void CTextureMgr::MarkAllKept() {
    for (auto& e : m_list0) if (e.texture) e.texture->m_keep = 1;
    for (auto& e : m_list1) if (e.texture) e.texture->m_keep = 1;
}

void CTextureMgr::PurgeNew() {
    for (auto it = m_list0.begin(); it != m_list0.end(); ) {
        if (it->texture && !it->texture->m_keep && it->texture->m_lockCount == 0) {
            delete it->texture;
            it = m_list0.erase(it);
        } else {
            ++it;
        }
    }
}

void CTextureMgr::PurgeStale() {
    DWORD now = timeGetTime();
    for (auto* lst : {&m_list0, &m_list1}) {
        for (auto it = lst->begin(); it != lst->end(); ) {
            if (it->texture && it->texture->m_lockCount == 0 && (now - it->texture->m_lastUse) > g_staleTime) {
                delete it->texture;
                it = lst->erase(it);
            } else {
                ++it;
            }
        }
    }
}

void CTextureMgr::Destroy(CTexture* tex) {
    if (!tex) return;
    for (auto* lst : {&m_list0, &m_list1}) {
        for (auto it = lst->begin(); it != lst->end(); ++it) {
            if (it->texture == tex) {
                delete it->texture;
                lst->erase(it);
                return;
            }
        }
    }
}

int CTextureMgr::IsLoaded(CTexture* tex) {
    for (auto* lst : {&m_list0, &m_list1})
        for (auto& e : *lst)
            if (e.texture == tex) return 1;
    return 0;
}

void CTextureMgr::DeleteAll() {
    for (auto& e : m_list0) delete e.texture;
    for (auto& e : m_list1) delete e.texture;
    m_list0.clear();
    m_list1.clear();
    m_bytes = 0;
}

extern int g_facesDrawn;
extern float g_brightness;
int g_noahAlphaZWrite = 1;

static inline DWORD scaleBrightnessARGB(DWORD c, float br) {
    if (br == 1.0f) return c;
    int r = static_cast<int>(((c >> 16) & 0xFF) * br);
    int g = static_cast<int>(((c >> 8)  & 0xFF) * br);
    int b = static_cast<int>(( c        & 0xFF) * br);
    if (r > 255) r = 255; else if (r < 0) r = 0;
    if (g > 255) g = 255; else if (g < 0) g = 0;
    if (b > 255) b = 255; else if (b < 0) b = 0;
    return (c & 0xFF000000u) | (static_cast<DWORD>(r) << 16) | (static_cast<DWORD>(g) << 8) | static_cast<DWORD>(b);
}

static void flushTextureQueue(CTexture* tex, const noah::gl::State3D& st, bool applyBrightness) {
    if (!tex || !tex->m_queue) return;
    GLuint glTex = ptrToGL(tex->m_texture);
    std::vector<CScreenVertex> batch;
    for (CTriRecord* rec = tex->m_queue; rec; rec = rec->next) {
        for (int k = 0; k < 3; ++k) {
            CScreenVertex v = rec->v[k];
            if (applyBrightness && g_brightness != 1.0f) {
                v.color = scaleBrightnessARGB(v.color, g_brightness);
            }
            batch.push_back(v);
        }
        g_facesDrawn++;
    }
    tex->m_queue = nullptr;
    if (!batch.empty()) {
        noah::gl::draw3DTriangles(glTex, batch.data(), batch.size(), st);
    }
}

void CTextureMgr::ClearQueues() {
    for (auto& e : m_list0) if (e.texture) e.texture->m_queue = nullptr;
    for (auto& e : m_list1) if (e.texture) e.texture->m_queue = nullptr;
}

void CTextureMgr::FlushQueues(CRC* rc, int pass) {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = true;
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = 240.0f / 255.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = rc ? rc->m_width : 640;
    st.screenH    = rc ? rc->m_height : 480;

    if (g_zBufferSort) {
        std::multimap<float, CTexture*> idx;
        for (auto& e : m_list0) {
            CTexture* tex = e.texture;
            if (tex && tex->m_queue) {
                idx.insert({tex->m_queue->v[0].rhw, tex});
            }
        }
        for (auto& kv : idx) {
            CTexture* t = kv.second;
            if ((t->m_transparent && pass) || (!t->m_transparent && !pass)) {
                flushTextureQueue(t, st, true);
            }
        }
    } else {
        for (auto& e : m_list0) {
            CTexture* tx = e.texture;
            if (!tx) continue;
            if ((tx->m_transparent && pass) || (!tx->m_transparent && !pass)) {
                flushTextureQueue(tx, st, true);
            }
        }
    }
}

void CTextureMgr::FlushQueuesAlpha(CRC* rc) {
    noah::gl::State3D st;
    st.depthTest  = true;
    st.depthWrite = (g_noahAlphaZWrite != 0);
    st.depthFunc  = GL_LEQUAL;
    st.alphaRef   = -1.0f;
    st.blend      = noah::gl::BlendMode3D::Alpha;
    st.fog        = true;
    st.screenW    = rc ? rc->m_width : 640;
    st.screenH    = rc ? rc->m_height : 480;

    if (g_zBufferSort) {
        std::multimap<float, CTexture*> idx;
        for (auto& e : m_list1) {
            CTexture* tex = e.texture;
            if (tex && tex->m_queue) {
                idx.insert({tex->m_queue->v[0].rhw, tex});
            }
        }
        for (auto& kv : idx) {
            flushTextureQueue(kv.second, st, true);
        }
    } else {
        for (auto& e : m_list1) {
            flushTextureQueue(e.texture, st, false);
        }
    }
}

// --- CTgaTextureMgr ---
CTgaTextureMgr::CTgaTextureMgr() : m_bytes(0) {}
CTgaTextureMgr::~CTgaTextureMgr() { DeleteAll(); }

CTexture* CTgaTextureMgr::Find(std::string name) {
    for (auto& kv : m_map) {
        if (strcmpi(kv.first.c_str(), name.c_str()) == 0) {
            if (kv.second) kv.second->m_lastUse = timeGetTime();
            return kv.second;
        }
    }
    return nullptr;
}

int CTgaTextureMgr::Load(const char* name) {
    if (!name) return 0;
    if (Find(name)) return 1;
    auto* tex = new CTexture();
    if (FAILED(tex->LoadTGA(name))) {
        delete tex;
        return 0;
    }
    tex->m_lastUse = timeGetTime();
    m_map[name] = tex;
    m_bytes += tex->m_width * tex->m_height * 4;
    return 1;
}

CTexture* CTgaTextureMgr::Get(const char* name) {
    if (!name) return nullptr;
    CTexture* t = Find(name);
    if (t) return t;
    Load(name);
    return Find(name);
}

void CTgaTextureMgr::Destroy(CTexture* tex) {
    for (auto it = m_map.begin(); it != m_map.end(); ++it) {
        if (it->second == tex) {
            DWORD bytes = tex ? static_cast<DWORD>(tex->m_width * tex->m_height * 4) : 0u;
            m_bytes = (m_bytes > bytes) ? (m_bytes - bytes) : 0u;
            delete it->second;
            m_map.erase(it);
            return;
        }
    }
}

void CTgaTextureMgr::DeleteAll() {
    for (auto& kv : m_map) delete kv.second;
    m_map.clear();
    m_bytes = 0;
}

void CTgaTextureMgr::Lock(CTexture* tex) { if (tex) tex->m_lockCount++; }
void CTgaTextureMgr::Unlock(CTexture* tex) { if (tex && tex->m_lockCount > 0) tex->m_lockCount--; }
void CTgaTextureMgr::MarkAllKept() { for (auto& kv : m_map) if (kv.second) kv.second->m_keep = 1; }
void CTgaTextureMgr::PurgeNew() {
    for (auto it = m_map.begin(); it != m_map.end(); ) {
        if (it->second && !it->second->m_keep && it->second->m_lockCount == 0) {
            DWORD bytes = static_cast<DWORD>(it->second->m_width * it->second->m_height * 4);
            m_bytes = (m_bytes > bytes) ? (m_bytes - bytes) : 0u;
            delete it->second;
            it = m_map.erase(it);
        } else ++it;
    }
}
void CTgaTextureMgr::PurgeStale() {
    DWORD now = timeGetTime();
    for (auto it = m_map.begin(); it != m_map.end(); ) {
        CTexture* tex = it->second;
        if (tex && tex->m_lockCount == 0 && (now - tex->m_lastUse) > g_staleTime) {
            DWORD bytes = static_cast<DWORD>(tex->m_width * tex->m_height * 4);
            m_bytes = (m_bytes > bytes) ? (m_bytes - bytes) : 0u;
            delete tex;
            it = m_map.erase(it);
        } else {
            ++it;
        }
    }
}
int CTgaTextureMgr::IsLoaded(CTexture* tex) {
    for (auto& kv : m_map) if (kv.second == tex) return 1;
    return 0;
}

// --- CDecal (16-bit ARGB1555 sprite frame texture) ---
CDecal::CDecal() : m_width(0), m_height(0), m_surface(nullptr), m_tmpSurface(nullptr), m_texture(nullptr) {
    std::memset(&m_ddsd, 0, sizeof(m_ddsd));
}

CDecal::~CDecal() {
    Release();
}

HRESULT CDecal::Create(int w, int h, int /*half*/) {
    m_width = w;
    m_height = h;
    return S_OK;
}

void CDecal::Upload(int w, int h, WORD* pixels, int /*half*/) {
    if (!pixels || w <= 0 || h <= 0) return;
    Release();
    m_width = w;
    m_height = h;
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4);
    for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        WORD p = pixels[i];
        // CSprRes encodes palette frames as ARGB1555 (bit 15 = alpha, 0 = transparent).
        uint8_t a = (p & 0x8000) ? 255 : 0;
        uint8_t r = static_cast<uint8_t>(((p >> 10) & 0x1F) * 255 / 31);
        uint8_t g = static_cast<uint8_t>(((p >> 5) & 0x1F) * 255 / 31);
        uint8_t b = static_cast<uint8_t>((p & 0x1F) * 255 / 31);
        rgba[i * 4 + 0] = r;
        rgba[i * 4 + 1] = g;
        rgba[i * 4 + 2] = b;
        rgba[i * 4 + 3] = a;
    }
    m_texture = glToPtr(noah::gl::uploadRGBA(rgba.data(), w, h, false));
}

void CDecal::Bind() {}

void CDecal::Release() {
    noah::gl::deleteTexture(ptrToGL(m_texture));
    m_texture = nullptr;
}

// --- CDispBmp (full-screen RLE CBitmapRes picture) ---
CDispBmp::CDispBmp() : m_surface(nullptr) {}
CDispBmp::~CDispBmp() { Release(); }

void CDispBmp::Load(CBitmapRes* bmp) {
    Release();
    if (!bmp || bmp->m_width <= 0 || bmp->m_height <= 0) return;
    int w = bmp->m_width;
    int h = bmp->m_height;
    std::vector<uint8_t> rgba(static_cast<size_t>(w) * h * 4, 0);

    for (int y = 0; y < h && y < static_cast<int>(bmp->m_rows.size()); ++y) {
        const BYTE* p = bmp->m_rows[y];
        if (!p) continue;
        int x = 0;
        while (x < w) {
            BYTE op = p[0];
            WORD count = static_cast<WORD>(p[1] | (p[2] << 8));
            p += 3;
            if (op == 0) {
                x += count;
            } else if (op == 1) {
                for (int i = 0; i < count && x < w; ++i, ++x) {
                    uint8_t a = p[0], b = p[1], g = p[2], r = p[3];
                    p += 4;
                    size_t dst = (static_cast<size_t>(y) * w + x) * 4;
                    rgba[dst + 0] = r;
                    rgba[dst + 1] = g;
                    rgba[dst + 2] = b;
                    rgba[dst + 3] = a;
                }
            } else if (op == 2) {
                for (int i = 0; i < count && x < w; ++i, ++x) {
                    WORD px = static_cast<WORD>(p[0] | (p[1] << 8));
                    p += 2;
                    size_t dst = (static_cast<size_t>(y) * w + x) * 4;
                    rgba[dst + 0] = static_cast<uint8_t>(((px >> 11) & 0x1F) * 255 / 31);
                    rgba[dst + 1] = static_cast<uint8_t>(((px >> 5) & 0x3F) * 255 / 63);
                    rgba[dst + 2] = static_cast<uint8_t>((px & 0x1F) * 255 / 31);
                    rgba[dst + 3] = 255;
                }
            } else if (op == 3) {
                for (int i = 0; i < count && x < w; ++i, ++x) {
                    uint8_t a = *p++;
                    size_t dst = (static_cast<size_t>(y) * w + x) * 4;
                    rgba[dst + 0] = 255;
                    rgba[dst + 1] = 255;
                    rgba[dst + 2] = 255;
                    rgba[dst + 3] = a;
                }
            } else {
                break;
            }
        }
    }

    GLuint tex = noah::gl::uploadRGBA(rgba.data(), w, h, true);
    m_surface = reinterpret_cast<IDirectDrawSurface4*>(static_cast<uintptr_t>(tex));
}

void CDispBmp::Draw() {
    GLuint tex = static_cast<GLuint>(reinterpret_cast<uintptr_t>(m_surface));
    if (tex) {
        noah::gl::drawFullscreenTexture(tex, g_h.m_dwRenderWidth ? static_cast<int>(g_h.m_dwRenderWidth) : 640, g_h.m_dwRenderHeight ? static_cast<int>(g_h.m_dwRenderHeight) : 480);
    }
}

void CDispBmp::Release() {
    GLuint tex = static_cast<GLuint>(reinterpret_cast<uintptr_t>(m_surface));
    if (tex) {
        noah::gl::deleteTexture(tex);
        m_surface = nullptr;
    }
}
