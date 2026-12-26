#include "platform/dialogue_history.h"

#include "Common.h"
#include "App.h"
#include "RC.h"
#include "Input.h"
#include "Controller.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "BitmapRes.h"
#include "UiHud.h"
#include "render/gl_loader.h"
#include "render/render3d_gl.h"
#include "platform/settings.h"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

extern int g_uiLeft;
extern int g_uiTop;

namespace noah {
namespace dialogue {

struct Entry {
    std::string text;
    int style = 0;
    std::string portrait;
    int kind = 0; // 0 dialogue, 1 crowd plate, 2 header plate
};

static std::vector<Entry> s_entries;
static bool s_toggle = false;
static bool s_active = false;
static bool s_closed = false;
static bool s_hideBox = false;

static void store(const std::string& text, int style, const std::string& portrait, int kind) {
    if (text.empty()) return;
    if (!s_entries.empty() && s_entries.back().text == text
        && s_entries.back().style == style && s_entries.back().portrait == portrait
        && s_entries.back().kind == kind) {
        return;
    }
    s_entries.push_back(Entry{text, style, portrait, kind});
    if (s_entries.size() > 200) {
        s_entries.erase(s_entries.begin());
    }
}

void remember(const std::string& text, int style, const std::string& portrait, bool newWindow) {
    if (text.empty()) return;
    if (!newWindow && !s_closed && !s_entries.empty() && s_entries.back().kind == 0) {
        s_closed = false;
        s_entries.back().text += '\n';
        s_entries.back().text += text;
        if (s_entries.back().portrait.empty())
            s_entries.back().portrait = portrait;
        return;
    }
    s_closed = false;
    store(text, style, portrait, 0);
}

void endWindow() {
    s_closed = true;
}

void rememberPlate(const std::string& text, int style, int kind) {
    store(text, style, std::string(), kind);
}

void requestToggle() { s_toggle = true; }

bool isHistoryActive() { return s_active; }

bool hideMessageBox() { return s_hideBox; }

bool consumeToggle() {
    bool v = s_toggle;
    s_toggle = false;
    return v;
}

static bool pairLead(unsigned char c) {
    return c >= 0x80 || c == '&';
}

static std::vector<std::string> wrapText(CRC* rc, const std::string& text, int limit) {
    std::vector<std::string> lines;
    std::string line;
    size_t i = 0;
    while (i < text.size()) {
        if (text[i] == '\n') {
            lines.push_back(line);
            line.clear();
            ++i;
            continue;
        }
        size_t start = i;
        unsigned char c = (unsigned char)text[i];
        size_t n = (pairLead(c) && i + 1 < text.size()) ? 2 : 1;
        std::string piece = text.substr(i, n);
        i += n;
        if (c == ' ' && line.empty()) continue;
        std::string trial = line + piece;
        if (!line.empty() && GetStringWidth(trial.c_str()) > limit) {
            size_t br = line.rfind(' ');
            if (br != std::string::npos && c != ' ') {
                lines.push_back(line.substr(0, br));
                line = line.substr(br + 1) + piece;
            } else {
                lines.push_back(line);
                line = (c == ' ') ? std::string() : piece;
            }
        } else {
            line = trial;
        }
        (void)start;
    }
    if (!line.empty() || lines.empty()) lines.push_back(line);
    return lines;
}

static int frameHeight(int lines) {
    int h = lines + 1;
    return h < 3 ? 3 : h;
}

static int framePixels(int heightCells) {
    return (int)(heightCells / 2.0f * 40.0f) + 16;
}



static void drawBackground(GLuint tex, float w, float h) {
    noah::gl::Vertex2D verts[6] = {
        {0.0f, 0.0f, 0.0f, 1.0f, 1, 1, 1, 1},
        {w,    0.0f, 1.0f, 1.0f, 1, 1, 1, 1},
        {w,    h,    1.0f, 0.0f, 1, 1, 1, 1},
        {0.0f, 0.0f, 0.0f, 1.0f, 1, 1, 1, 1},
        {w,    h,    1.0f, 0.0f, 1, 1, 1, 1},
        {0.0f, h,    0.0f, 0.0f, 1, 1, 1, 1},
    };
    noah::gl::draw2DPrimitives(GL_TRIANGLES, tex, verts, 6, false, true);
}

void runHistory(CRC* rc) {
    if (s_active) return;
    s_active = true;
    GLuint bgTex = 0;
    int fbW = 640, fbH = 480;
    if (SDL_Window* win = SDL_GL_GetCurrentWindow()) {
        SDL_GetWindowSizeInPixels(win, &fbW, &fbH);
    }
    int vx = 0, vy = 0, vw = fbW, vh = fbH;
    noah::settings::computeViewport(fbW, fbH, vx, vy, vw, vh);
    glGenTextures(1, &bgTex);
    glBindTexture(GL_TEXTURE_2D, bgTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, vx, vy, vw, vh, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    GLuint cleanTex = 0;
    s_hideBox = true;
    noah::settings::redrawingBackground = true;
    rc->m_frame++;
    bool redrew = noah::settings::redrawNotedBackground();
    noah::settings::redrawingBackground = false;
    s_hideBox = false;
    if (redrew) {
        glGenTextures(1, &cleanTex);
        glBindTexture(GL_TEXTURE_2D, cleanTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, vx, vy, vw, vh, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    int scroll = 0;
    bool dragging = false;
    int dragGrab = 0;
    bool hWasDown = true;
    bool escWasDown = IsActionDown(ACTION_CANCEL) != 0;
    bool upWas = false;
    bool downWas = false;

    while (!g_quit) {
        WaitFrame();
        if (g_quit) break;
        g_mouse.Poll();

        bool hDown = IsActionDown(ACTION_HISTORY) != 0;
        bool escDown = IsActionDown(ACTION_CANCEL) != 0;
        bool toggled = consumeToggle();
        if ((hDown && !hWasDown) || (escDown && !escWasDown) || toggled) {
            break;
        }
        hWasDown = hDown;
        escWasDown = escDown;

        bool up = IsActionDown(ACTION_UP) != 0 || (g_keyPad && g_keyPad->GetDirection() == 1);
        bool down = IsActionDown(ACTION_DOWN) != 0 || (g_keyPad && g_keyPad->GetDirection() == 5);
        if (up && !upWas) scroll += 40;
        if (down && !downWas) scroll -= 40;
        upWas = up;
        downWas = down;
        int wheel = g_mouse.GetWheel();
        if (wheel > 0) scroll += 40;
        if (wheel < 0) scroll -= 40;
        if (scroll < 0) scroll = 0;

        struct Box {
            int index;
            std::vector<std::string> lines;
            int cells;
            int pix;
            int gap;
        };
        std::vector<Box> boxes;
        int total = 0;
        for (int i = 0; i < (int)s_entries.size(); ++i) {
            Box b;
            b.index = i;
            if (s_entries[i].kind != 0) {
                b.lines.push_back(s_entries[i].text);
                b.cells = 1;
                b.pix = 36;
                b.gap = 24;
            } else {
                b.lines = wrapText(rc, s_entries[i].text, 540);
                b.cells = frameHeight((int)b.lines.size());
                b.pix = framePixels(b.cells);
                b.gap = 24;
            }
            boxes.push_back(b);
            total += b.pix + b.gap;
        }
        int oldestGap = boxes.empty() ? 0 : boxes.front().gap;
        const int topAnchor = 52;
        const int bottomInset = 24;
        int maxScroll = total - oldestGap - rc->m_height + bottomInset + topAnchor;
        if (maxScroll < 0) maxScroll = 0;
        if (scroll > maxScroll) scroll = maxScroll;

        int barX = rc->m_width - 18;
        int barTop = 4;
        int barBottom = rc->m_height - 4;
        int trackTop = barTop + 24;
        int trackBottom = barBottom - 24;
        int thumbH = 22;
        int travel = trackBottom - trackTop - 20;
        if (travel < 1) travel = 1;
        int thumbY = trackTop;
        if (maxScroll > 0)
            thumbY = trackTop + travel * (maxScroll - scroll) / maxScroll;

        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        bool leftDown = g_mouse.m_down[0] != 0;
        bool leftPressed = g_mouse.GetLeftButton() == KEY_PRESSED;
        if (!leftDown) dragging = false;
        if (maxScroll > 0 && leftPressed && mx >= barX - 10 && mx <= barX + 10) {
            if (my >= barTop && my < trackTop) {
                scroll += 40;
            } else if (my > trackBottom && my <= barBottom) {
                scroll -= 40;
            } else if (my >= thumbY && my <= thumbY + thumbH) {
                dragging = true;
                dragGrab = my - thumbY;
            } else if (my >= trackTop && my <= trackBottom) {
                dragging = true;
                dragGrab = thumbH / 2;
            }
        }
        if (dragging && maxScroll > 0) {
            int pos = my - dragGrab - trackTop;
            if (pos < 0) pos = 0;
            if (pos > travel) pos = travel;
            scroll = maxScroll - pos * maxScroll / travel;
        }
        if (scroll < 0) scroll = 0;
        if (scroll > maxScroll) scroll = maxScroll;
        if (maxScroll > 0)
            thumbY = trackTop + travel * (maxScroll - scroll) / maxScroll;

        rc->Clear(1);
        if (rc->BeginScene()) {
            glDisable(GL_DEPTH_TEST);
            GLuint backTex = cleanTex ? cleanTex : bgTex;
            if (backTex) {
                drawBackground(backTex, static_cast<float>(rc->m_width), static_cast<float>(rc->m_height));
            }
            rc->Dim(0.45f);
            int y = rc->m_height - 24 + scroll;
            for (int i = (int)boxes.size() - 1; i >= 0; --i) {
                y -= boxes[i].pix;
                int x = rc->m_halfWidth - 300;
                if (y + boxes[i].pix > 0 && y < rc->m_height + 40) {
                    const Entry& e = s_entries[boxes[i].index];
                    if (e.kind != 0) {
                        int w = GetStringWidth(e.text.c_str()) + 40;
                        int cells = (w - 40) / 40;
                        int plateW = (cells + 2) * 40;
                        int px = rc->m_halfWidth - plateW / 2;
                        DrawFrameRow(rc, px, y, cells, e.kind == 2 ? 0 : e.style, 0xFFFFFFFF);
                    } else {
                        DrawMessageFrame(rc, x, y, 14, boxes[i].cells,
                                         e.style, 0xFFFFFFFF, false);
                    }
                }
                y -= boxes[i].gap;
            }
            rc->EndScene();
        }
        if (rc->Lock()) {
            int y = rc->m_height - 24 + scroll;
            for (int i = (int)boxes.size() - 1; i >= 0; --i) {
                y -= boxes[i].pix;
                const Entry& e = s_entries[boxes[i].index];
                if (e.kind != 0) {
                    int w = GetStringWidth(e.text.c_str()) + 40;
                    int cells = (w - 40) / 40;
                    int plateW = (cells + 2) * 40;
                    int tx = rc->m_halfWidth - plateW / 2;
                    int ty = y - 19;
                    if (ty > -20 && ty < rc->m_height) {
                        rc->DrawStringInv(tx, ty, e.text.c_str(), 0, 255, 255, 255);
                    }
                } else {
                    for (int li = 0; li < (int)boxes[i].lines.size(); ++li) {
                        int ty = y - 16 + li * 20;
                        if (ty > -20 && ty < rc->m_height) {
                            rc->DrawStringInv(rc->m_halfWidth - 289, ty,
                                              boxes[i].lines[li].c_str(), 0, 255, 255, 255);
                        }
                    }
                }
                y -= boxes[i].gap;
            }
            rc->Unlock();
        }
        if (maxScroll > 0 && rc->BeginScene()) {
            CActRes* barAct = (CActRes*)GetResMgr()->Get("system/widget.act");
            CSprRes* barSpr = (CSprRes*)GetResMgr()->Get("system/widget.spr");
            int upMotion = 0;
            int downMotion = 0;
            int thumbMotion = 0;
            bool onBarX = mx >= barX - 10 && mx <= barX + 10;
            if (dragging) {
                upMotion = 2;
                downMotion = 2;
                thumbMotion = 2;
            } else if (onBarX) {
                if (my >= barTop && my < trackTop)
                    upMotion = 1;
                else if (my > trackBottom && my <= barBottom)
                    downMotion = 1;
                else if (my >= thumbY && my <= thumbY + thumbH)
                    thumbMotion = 1;
            }
            for (int ty = trackTop; ty < trackBottom; ty += 20)
                rc->DrawAct(barX, ty, barAct, barSpr, 1, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(barX, barTop + 24, barAct, barSpr, 2, upMotion, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(barX, barBottom - 24, barAct, barSpr, 0, downMotion, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->DrawAct(barX, thumbY, barAct, barSpr, 3, thumbMotion, 1.0f, 0, 0xFFFFFFFF, 1);
            rc->EndScene();
        }
        if (rc->BeginScene()) {
            if (CResMgr* rm = GetResMgr()) {
                rc->DrawAct(g_mouse.GetX(), g_mouse.GetY(),
                            static_cast<CActRes*>(rm->Get("system\\cursors.act")),
                            static_cast<CSprRes*>(rm->Get("system\\cursors.spr")),
                            2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            }
            rc->EndScene();
        }
        rc->Present();
    }

    if (bgTex) {
        rc->Clear(1);
        if (rc->BeginScene()) {
            glDisable(GL_DEPTH_TEST);
            drawBackground(bgTex, static_cast<float>(rc->m_width), static_cast<float>(rc->m_height));
            rc->EndScene();
        }
        glDeleteTextures(1, &bgTex);
    }
    if (cleanTex) {
        glDeleteTextures(1, &cleanTex);
    }
    consumeToggle();
    s_active = false;
    ResetFrameTimer();
}

} // namespace dialogue
} // namespace noah
