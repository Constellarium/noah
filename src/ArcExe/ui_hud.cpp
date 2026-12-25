// ui_hud.cpp
//
// Free drawing helpers for the screens: sprite-font text and numbers,
// the animated cursors and the window frames. The file was compiled
// with /Gr (like the whole project; tools/ArcExe/build.sh), so every
// function here takes the render context in ecx and its second
// argument in edx.

#include "Common.h"
#include <d3d.h>
#include "RC.h"
#include "Device.h"
#include "ResMgr.h"
#include "Sprite.h"
#include "ActRes.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "BitmapRes.h"
#include "App.h"
#include "UiHud.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// the advance (pixels) and the vertical offset of
// each of the 0x83 glyphs of system/font.spr. Frames 0-9 are the digits,
// 10-35 upper case, 36-61 lower case, 62-123 the same in the second
// set, and 124-130 the signs / % . ( ) - +.
int g_fontAdvance[0x83] = {
    6, 5, 6, 6, 7, 6, 6, 6, 6, 6, 9, 8, 9, 9, 7, 8, 10, 8, 3, 7, 8, 7, 10, 8,
    11, 8, 10, 8, 8, 9, 9, 9, 11, 9, 9, 8, 8, 7, 7, 7, 7, 7, 7, 7, 3, 6, 7, 3,
    9, 7, 7, 7, 7, 5, 6, 5, 7, 7, 7, 8, 8, 6, 6, 5, 6, 6, 7, 6, 6, 6, 6, 6,
    9, 8, 9, 9, 7, 8, 10, 8, 3, 7, 8, 7, 10, 8, 11, 8, 10, 8, 8, 9, 9, 9, 11,
    9, 9, 8, 8, 7, 7, 7, 7, 7, 7, 7, 3, 6, 7, 3, 9, 7, 7, 7, 7, 5, 6, 5, 7, 7,
    7, 8, 8, 6, 5, 9, 3, 5, 5, 5, 5
};
int g_fontYOffset[0x83] = {
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 3, 0, 3, 0, 3, 0, 1, 1, 0, 0,
    3, 3, 3, 3, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 3, 0, 3, 0, 3, 0, 3, 0, 1, 1, 0, 0, 3, 3, 3, 3, 3, 3, 3, 1, 3, 3,
    3, 3, 3, 3, 1, 1, 8, 0, 0, 4, 2
};

// the advance of the 62 glyphs of system/system.spr (digits,
// upper case, lower case).
int g_systemAdvance[62] = {
    10, 9, 11, 10, 8, 8, 11, 9, 4, 8, 9, 8, 11, 9, 12, 9, 12, 9, 9, 8, 10,
    10, 13, 10, 10, 9, 9, 8, 8, 8, 8, 8, 8, 8, 4, 7, 8, 4, 10, 8, 8, 8, 8, 6,
    7, 6, 8, 8, 10, 9, 9, 7, 7, 6, 8, 7, 8, 7, 7, 7, 7, 7
};

// the advance of the ten digits of system/battletext.spr.
int g_battleDigitAdvance[10] = { 17, 13, 16, 16, 18, 16, 16, 15, 16, 15 };

// One pre-transformed vertex at depth 1e-6 with rhw 0.999999 and no
// texture coordinates. The fields go in this order in every vertex.
#define SET_VERTEX(v, x, y, c)  \
    (v).sx = (float)(x);        \
    (v).sy = (float)(y);        \
    (v).sz = 1e-6f;             \
    (v).rhw = 0.999999f;        \
    (v).tu = 0;                 \
    (v).tv = 0;                 \
    (v).color = (c);

// a translucent blue box with a vertical gradient and a
// two-line bevelled outline (dark grey outside, white inside). The box
// is `width` x `height` pixels; hAlign / vAlign 0, 1, 2 place it at the
// left / centre / right (top / middle / bottom) of the screen, moved by
// (x, y). The last two arguments are not used. No caller: dead code.
void DrawGradientBox(CRC* rc, int width, int height, int x, int y,
                     int hAlign, int vAlign, int unused1, int unused2)
{
    IDirect3DDevice3* dev = rc->GetDevice();
    DWORD fill[4];          // the gradient, top left to bottom right
    D3DTLVERTEX v[9];
    HRESULT hr;
    int x1;                 // the box
    DWORD lineCol;
    int x2;
    int y1;
    int y2;

    switch (hAlign)
    {
    case 0:
        x1 = x;
        x2 = x + width;
        break;
    case 1:
        x1 = (rc->m_width - width) / 2 + x;
        x2 = (rc->m_width + width) / 2 + x;
        break;
    case 2:
        x1 = rc->m_width - width + x;
        x2 = rc->m_width + x;
        break;
    }
    switch (vAlign)
    {
    case 0:
        y1 = y;
        y2 = y + height;
        break;
    case 1:
        y1 = (rc->m_height - height) / 2 + y;
        y2 = (rc->m_height + height) / 2 + y;
        break;
    case 2:
        y1 = rc->m_height - height + y;
        y2 = rc->m_height + y;
        break;
    }

    RECT box = { x1, y1, x2, y2 };
    rc->FillRect(&box, 0xDF0000CF, 1);
    rc->DrawFrame(&box, 0xFFFFFFFF);
}

// draw `text` with system/font.spr, the baseline 11 pixels
// below y. Digits and letters map to glyphs; `secondSet` picks the
// second set for them. A space advances 5 pixels, / % . ( ) - + have
// glyphs of their own, and every other character is skipped.
void DrawFontText(CRC* rc, int x, int y, const char* text, int secondSet)
{
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/font.spr");
    int advance;
    int ch;
    int dy;

    while ((ch = *text++) != 0)
    {
        if (ch >= '0' && ch <= '9')
            ch -= '0';
        else if (ch >= 'a' && ch <= 'z')
            ch -= 'a' - 36;
        else if (ch >= 'A' && ch <= 'Z')
            ch -= 'A' - 10;
        else if (ch == ' ')
        {
            x += 5;
            continue;
        }
        else if (ch == '/')
            ch = 124;
        else if (ch == '%')
            ch = 125;
        else if (ch == '.')
            ch = 126;
        else if (ch == '(')
            ch = 127;
        else if (ch == ')')
            ch = 128;
        else if (ch == '-')
            ch = 129;
        else if (ch == '+')
            ch = 130;
        else
            continue;

        if (ch <= 61 && secondSet)
            ch += 62;
        advance = GetFontGlyph(ch, &dy);
        rc->DrawSpr(x, y + dy - 11, spr, ch, -1);
        x += advance;
    }
}

// the frame advance of glyph `ch` of system/font.spr, and its
// vertical offset in *dy. 0 for a glyph number out of range.
int GetFontGlyph(int ch, int* dy)
{
    if (ch < 0 || ch >= 0x83)
        return 0;
    *dy = g_fontYOffset[ch];
    return g_fontAdvance[ch];
}

// the same, with the text ending at x (right-aligned).
void DrawFontTextRight(CRC* rc, int x, int y, const char* text, int secondSet)
{
    DrawFontText(rc, x - GetFontTextWidth(text), y, text, secondSet);
}

// the width of `text` in system/font.spr.
int GetFontTextWidth(const char* text)
{
    int c;
    int total = 0;
    int dy;

    while ((c = *text++) != 0)
    {
        if (c >= '0' && c <= '9')
            c -= '0';
        else if (c >= 'a' && c <= 'z')
            c -= 'a' - 36;
        else if (c >= 'A' && c <= 'Z')
            c -= 'A' - 10;
        else if (c == ' ')
        {
            total += 5;
            continue;
        }
        else if (c == '/')
            c = 124;
        else if (c == '%')
            c = 125;
        else if (c == '.')
            c = 126;
        else if (c == '(')
            c = 127;
        else if (c == ')')
            c = 128;
        else if (c == '-')
            c = 129;
        else if (c == '+')
            c = 130;
        else
            continue;

        total += GetFontGlyph(c, &dy);
    }
    return total;
}

// draw `value` with system/font.spr from x to the right, six
// pixels per digit. `set` picks the glyph set (0 or 1); the minus sign
// has a glyph of its own, 4 pixels lower.
void DrawFontNumber(CRC* rc, int x, int y, int value, int set)
{
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/font.spr");
    int frame;
    int offY;
    char numBuf[80];
    unsigned int n;

    itoa(value, numBuf, 10);
    for (n = 0; n < strlen(numBuf); n++)
    {
        frame = numBuf[n] - '0' + set * 62;
        if (numBuf[n] == '-')
        {
            frame = 129;
            offY = 4;
        }
        else
            offY = 0;
        rc->DrawSpr(x, y + offY - 11, spr, frame, -1);
        x += 6;
    }
}

// the same, ending at x (right-aligned).
void DrawFontNumberRight(CRC* rc, int x, int y, int value, int set)
{
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/font.spr");
    int frame;
    int offY;
    char numBuf[80];
    unsigned int n;

    itoa(value, numBuf, 10);
    x -= strlen(numBuf) * 6;
    for (n = 0; n < strlen(numBuf); n++, x += 6)
    {
        frame = numBuf[n] - '0' + set * 62;
        if (numBuf[n] == '-')
        {
            frame = 129;
            offY = 4;
        }
        else
            offY = 0;
        rc->DrawSpr(x, y + offY - 11, spr, frame, -1);
    }
}

// draw `value` with the battle digits (system/battletext,
// action 12) and a sign (action 2) 5 pixels after x. A minus sign
// becomes frame 'a' - '0' (49).
//
// BUG-UI-004: battle-number advance after a minus sign read out of bounds of g_battleDigitAdvance[10].
static int GetBattleDigitAdvance(char ch)
{
    if (ch >= '0' && ch <= '9')
        return g_battleDigitAdvance[ch - '0'];
    return 14;
}

void DrawBattleNumber(CRC* rc, int x, int y, int value)
{
    char buf[80];
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/battletext.spr");
    CActRes* act = (CActRes*)GetResMgr()->Get("system/battletext.act");
    unsigned int i;

    itoa(value, buf, 10);
    if (buf[0] == '-')
        buf[0] = 'a';
    for (i = 0; i < strlen(buf); i++)
    {
        rc->DrawAct(x, y, act, spr, 12, buf[i] - '0', 1.0f, 0, -1, 1);
        x += GetBattleDigitAdvance(buf[i]) - 2;
    }
    rc->DrawAct(x + 5, y, act, spr, 2, 0, 1.0f, 0, -1, 1);
}

// the same without the sign, in action 9 + style.
void DrawBattleDigits(CRC* rc, int x, int y, int value, int style)
{
    char buf[80];
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/battletext.spr");
    CActRes* act = (CActRes*)GetResMgr()->Get("system/battletext.act");
    unsigned int i;

    itoa(value, buf, 10);
    if (buf[0] == '-')
        buf[0] = 'a';
    for (i = 0; i < strlen(buf); i++)
    {
        rc->DrawAct(x, y, act, spr, style + 9, buf[i] - '0', 1.0f, 0, -1, 1);
        x += GetBattleDigitAdvance(buf[i]) - 5;
    }
}

// the same, ending at x (right-aligned).
void DrawBattleDigitsRight(CRC* rc, int x, int y, int value, int style)
{
    char buf[80];
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/battletext.spr");
    CActRes* act = (CActRes*)GetResMgr()->Get("system/battletext.act");
    unsigned int i;

    itoa(value, buf, 10);
    for (i = 0; i < strlen(buf); i++)
        x -= GetBattleDigitAdvance(buf[i]) - 5;
    if (buf[0] == '-')
        buf[0] = 'a';
    for (i = 0; i < strlen(buf); i++)
    {
        rc->DrawAct(x, y, act, spr, style + 9, buf[i] - '0', 1.0f, 0, -1, 1);
        x += GetBattleDigitAdvance(buf[i]) - 5;
    }
}

// draw `value` with system/system.spr from x to the right, six
// pixels per digit, standing on y. `set` picks a row of ten digits.
// No caller: dead code.
void DrawSystemNumber(CRC* rc, int x, int y, int value, int set)
{
    char buf[80];
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/system.spr");
    unsigned int i;

    itoa(value, buf, 10);
    for (i = 0; i < strlen(buf); i++, x += 6)
        rc->DrawSpr(x, y - spr->m_frames[buf[i] - '0' + set * 10]->m_height,
                    spr, buf[i] - '0' + set * 10, -1);
}

// the same, ending at x (right-aligned). No caller.
void DrawSystemNumberRight(CRC* rc, int x, int y, int value, int set)
{
    char buf[80];
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/system.spr");
    unsigned int i;

    itoa(value, buf, 10);
    x -= strlen(buf) * 6;
    for (i = 0; i < strlen(buf); i++, x += 6)
        rc->DrawSpr(x, y - spr->m_frames[buf[i] - '0' + set * 10]->m_height,
                    spr, buf[i] - '0' + set * 10, -1);
}

// draw `text` with system/system.spr, standing on y: digits
// (8 pixels; `set` picks a row of ten), / (8), % - . ! (7) and a space
// (7). Other characters are skipped. The digit's height is always taken
// from the first row. Used for the HP / MP figures.
void DrawSystemText(CRC* rc, int x, int y, const char* text, int set)
{
    CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/system.spr");
    unsigned int i;

    for (i = 0; i < strlen(text); i++)
    {
        if (text[i] != ' ')
        {
            if (text[i] == '/')
            {
                rc->DrawSpr(x, y - spr->m_frames[57]->m_height, spr, 57, -1);
                x += 8;
            }
            else if (text[i] == '%')
            {
                rc->DrawSpr(x, y - spr->m_frames[54]->m_height, spr, 54, -1);
                x += 7;
            }
            else if (text[i] == '-')
            {
                rc->DrawSpr(x, y - spr->m_frames[56]->m_height, spr, 56, -1);
                x += 7;
            }
            else if (text[i] == '.')
            {
                rc->DrawSpr(x, y - spr->m_frames[55]->m_height, spr, 55, -1);
                x += 7;
            }
            else if (text[i] == '!')
            {
                rc->DrawSpr(x, y - spr->m_frames[54]->m_height, spr, 54, -1);
                x += 7;
            }
            else if (text[i] >= '0' && text[i] <= '9')
            {
                rc->DrawSpr(x, y - spr->m_frames[text[i] - '0']->m_height,
                            spr, text[i] - '0' + set * 10, -1);
                x += 8;
            }
        }
        else
            x += 7;
    }
}

// the same, ending at x (right-aligned). The width counts / as
// 9 and % . and digits as 8; a space and - . ! are not counted, so text
// with them ends past x.
void DrawSystemTextRight(CRC* rc, int x, int y, const char* text, int set)
{
    int len = 0;
    unsigned int i;

    for (i = 0; i < strlen(text); i++)
    {
        if (text[i] != ' ')
        {
            if (text[i] == '/')
                len += 9;
            else if (text[i] == '%')
                len += 8;
            else if (text[i] == '.')
                len += 8;
            else if (text[i] >= '0' && text[i] <= '9')
                len += 8;
        }
        else
            len += 0;
    }
    DrawSystemText(rc, x - len, y, text, set);
}

// big title text from bitmap letters (the one caller is the
// title screen). A text starting with '&' names one ready-made picture
// under userinterface/font/. Otherwise each letter is its own bitmap:
// the first letter big_<c>.bmp (52 pixels on), the rest small_<c>.bmp
// (15 on); a space moves 10.
void DrawBitmapText(CRC* rc, int x, int y, const char* text, DWORD rgb)
{
    unsigned int j;
    char buf[40];

    if (text[0] == '&')
    {
        std::string name("userinterface/font/");
        unsigned int i;

        for (i = 1; i < strlen(text); i++)
            name += text[i];
        DrawBitmap(rc, x, y, name.c_str(), 1, rgb);
    }
    else
    {
        for (j = 0; j < strlen(text); j++)
        {
            if (j == 0)
            {
                sprintf(buf, "userinterface/font/big_%c.bmp", text[j]);
                DrawBitmap(rc, x, y, buf, 1, rgb);
                x += 52;
            }
            else if (text[j] != ' ')
            {
                if (text[j] == '-')
                {
                    DrawBitmap(rc, x, y, "userinterface/font/small_-.bmp", 1,
                               rgb);
                    x += 15;
                }
                else
                {
                    sprintf(buf, "userinterface/font/small_%c.bmp", text[j]);
                    DrawBitmap(rc, x, y, buf, 1, rgb);
                    x += 15;
                }
            }
            else
                x += 10;
        }
    }
}

// the turning "more" mark of the message window: frame 7 of
// system/cursors.spr drawn six times, 20 degrees apart and fading, while
// the angle goes round by 2 degrees a call.
void DrawMoreMark(CRC* rc, int x, int y)
{
    static int s_angle = 0; // 00E2D0D8
    CSprRes* spr;

    s_angle += 2;
    if (s_angle > 360)
        s_angle -= 360;
    spr = (CSprRes*)GetResMgr()->Get("system/cursors.spr");
    rc->DrawSprFrame(x, y, spr->m_frames[7], 1.0f, s_angle, 0xFFFFFFFF, 1);
    rc->DrawSprFrame(x, y, spr->m_frames[7], 1.0f, s_angle + 20, 0xFFFFEEEE, 1);
    rc->DrawSprFrame(x, y, spr->m_frames[7], 1.0f, s_angle + 40, 0xFFFFDDDD, 1);
    rc->DrawSprFrame(x, y, spr->m_frames[7], 1.0f, s_angle + 60, 0xFFFFCCCC, 1);
    rc->DrawSprFrame(x, y, spr->m_frames[7], 1.0f, s_angle + 80, 0xFFFFBBBB, 1);
    rc->DrawSprFrame(x, y, spr->m_frames[7], 1.0f, s_angle + 100, 0xFFEEAAAA, 1);
}

// action 8 of system/cursors.act. A frame lasts four calls;
// after the last frame the delay counter is set to -100, a pause of 104
// calls before the animation starts again.
void DrawCursorAct8(CRC* rc, int x, int y)
{
    static int s_frame = 0; // 00E2D0DC
    static int s_delay = 0; // 00E2D0E0
    CActRes* act = (CActRes*)GetResMgr()->Get("system/cursors.act");

    if (s_delay++ >= 3)
    {
        s_delay = 0;
        s_frame++;
        if (s_frame > act->GetFrameCount(8) - 1)
        {
            s_delay = -100;
            s_frame = 0;
        }
    }
    rc->DrawAct(x, y, act,
                (CSprRes*)GetResMgr()->Get("system/cursors.spr"),
                8, s_frame, 1.0f, 0, 0xFFFFFFFF, 1);
}

// BUG-UI-005: the mouse cursor frame counter was wrapped but never advanced.
void DrawCursor(CRC* rc, int x, int y)
{
    static int s_frame = 0; // 00E2D0E4
    static int s_delay = 0;
    CActRes* act = (CActRes*)GetResMgr()->Get("system/cursors.act");

    if (s_delay++ >= 3)
    {
        s_delay = 0;
        s_frame++;
        if (s_frame > act->GetFrameCount(2) - 1)
            s_frame = 0;
    }
    rc->DrawAct(x, y, act,
                (CSprRes*)GetResMgr()->Get("system/cursors.spr"),
                2, s_frame, 1.0f, 0, 0xFFFFFFFF, 1);
}

// the message window frame from system/dlgFrame, frames 0-8 of
// action `style` as a nine-slice: width cells of 40 pixels across and
// height rows 20 pixels apart. Style 2 also fades in the name tab
// (action 13) over half a second after g_dialogTime.
void DrawMessageFrame(CRC* rc, int x, int y, int width, int height,
                      int style, DWORD colour, bool bubbles)
{
    int i;
    int j;
    int k;
    CActRes* frameAct;
    CSprRes* frameSpr;
    DWORD alphaColor;

    frameAct = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    frameSpr = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");

    rc->DrawAct(x, y, frameAct, frameSpr, style, 0, 1.0f, 0, colour, 1);
    for (i = 1; i <= width; i++)
        rc->DrawAct(x + i * 40, y, frameAct, frameSpr, style, 1, 1.0f, 0,
                    colour, 1);
    rc->DrawAct(x + i * 40, y, frameAct, frameSpr, style, 2, 1.0f, 0,
                colour, 1);

    for (j = 2; j < height; j++)
    {
        rc->DrawAct(x, (int)(y + j / 2.0f * 40.0f - 20.0f), frameAct,
                    frameSpr, style, 3, 1.0f, 0, colour, 1);
        for (k = 1; k <= width; k++)
            rc->DrawAct(x + k * 40, (int)(y + j / 2.0f * 40.0f - 20.0f),
                        frameAct, frameSpr, style, 4, 1.0f, 0, colour, 1);
        rc->DrawAct(x + k * 40, (int)(y + j / 2.0f * 40.0f - 20.0f),
                    frameAct, frameSpr, style, 5, 1.0f, 0, colour, 1);
    }

    rc->DrawAct(x, (int)(y + j / 2.0f * 40.0f - 3.0f), frameAct, frameSpr,
                style, 6, 1.0f, 0, colour, 1);
    for (i = 1; i <= width; i++)
        rc->DrawAct(x + i * 40, (int)(y + j / 2.0f * 40.0f - 3.0f),
                    frameAct, frameSpr, style, 7, 1.0f, 0, colour, 1);
    rc->DrawAct(x + i * 40, (int)(y + j / 2.0f * 40.0f - 3.0f), frameAct,
                frameSpr, style, 8, 1.0f, 0, colour, 1);

    if (style == 2 && bubbles)
    {
        alphaColor = (colour & 0x00FFFFFF)
                   | (((timeGetTime() - g_dialogTime) * 204 / 500 < 204
                       ? (timeGetTime() - g_dialogTime) * 204 / 500
                       : 204) << 24);
        rc->DrawAct(x + width * 40 / 2 + 15, y - 33, frameAct, frameSpr, 13,
                    0, 1.0f, 0, alphaColor, 1);
    }
}

// an older dialogue box from five pictures 대사창\대사창0-4.tga
// side by side along the bottom of the screen (134 to 6 pixels above
// it). Nothing calls it, and x and y are not used. The alpha 64.0 is far
// above DrawTexture's 0-1 range.
void DrawTgaDialogBox(CRC* rc, int x, int y)
{
    int i = 0;
    int posX = 0;
    int posY = rc->m_height - 134;
    RECT rect;
    char name[40];

    for (i = 0; i < 5; i++)
    {
        rect.left = posX + i * rc->m_width / 5;
        rect.top = posY;
        rect.right = posX + (i + 1) * rc->m_width / 5;
        rect.bottom = rc->m_height - 6;
        sprintf(name, "\xb4\xeb\xbb\xe7\xc3\xa2\\\xb4\xeb\xbb\xe7\xc3\xa2%d.tga", i);
        rc->DrawTexture(&rect, g_tgaTextures.Get(name), 64.0f, 0xFFFFFF, 1, 1);
    }
}

// a frame two rows high (the second 16 pixels down) and
// width cells of 40 pixels across, from frames 0-2 and 6-8 of action
// `style` of system/dlgFrame.
void DrawFrameRow(CRC* rc, int x, int y, int width, int style, DWORD colour)
{
    int i;
    CActRes* frameAct;
    CSprRes* frameSpr;

    frameAct = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    frameSpr = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");

    rc->DrawAct(x, y, frameAct, frameSpr, style, 0, 1.0f, 0, colour, 1);
    for (i = 1; i <= width; i++)
        rc->DrawAct(x + i * 40, y, frameAct, frameSpr, style, 1, 1.0f, 0,
                    colour, 1);
    rc->DrawAct(x + i * 40, y, frameAct, frameSpr, style, 2, 1.0f, 0,
                colour, 1);

    rc->DrawAct(x, y + 16, frameAct, frameSpr, style, 6, 1.0f, 0, colour, 1);
    for (i = 1; i <= width; i++)
        rc->DrawAct(x + i * 40, y + 16, frameAct, frameSpr, style, 7, 1.0f,
                    0, colour, 1);
    rc->DrawAct(x + i * 40, y + 16, frameAct, frameSpr, style, 8, 1.0f, 0,
                colour, 1);
}

// the generic dialog frame, a nine-slice from system/dlgFrame
// with 20-pixel cells: width + 1 cells across between the corners and
// height rows. Style 1-4 picks action 7-10 (anything else action 7).
// Style 0 adds frame 9 of action 3 at the corner; style 3 fades in the
// name tab like DrawMessageFrame.
void DrawDialogFrame(CRC* rc, int x, int y, int width, int height, int style,
                     DWORD colour, int zWrite)
{
    int action;
    int i;
    int j;
    int k;
    CActRes* frameAct;
    CSprRes* frameSpr;
    DWORD alphaColor;

    frameAct = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    frameSpr = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");

    if (style == 1)
        action = 7;
    else if (style == 2)
        action = 8;
    else if (style == 3)
        action = 9;
    else if (style == 4)
        action = 10;
    else
        action = 7;

    rc->DrawAct(x, y, frameAct, frameSpr, action, 0, 1.0f, 0, colour, zWrite);
    for (i = 0; i <= width; i++)
        rc->DrawAct(x + i * 20 + 10, y, frameAct, frameSpr, action, 1, 1.0f,
                    0, colour, zWrite);
    rc->DrawAct(x + i * 20, y, frameAct, frameSpr, action, 2, 1.0f, 0,
                colour, zWrite);

    for (j = 1; j < height; j++)
    {
        rc->DrawAct(x, y + j * 20, frameAct, frameSpr, action, 3, 1.0f, 0,
                    colour, zWrite);
        for (k = 0; k <= width; k++)
            rc->DrawAct(x + k * 20 + 10, y + j * 20, frameAct, frameSpr,
                        action, 4, 1.0f, 0, colour, zWrite);
        rc->DrawAct(x + k * 20, y + j * 20, frameAct, frameSpr, action, 5,
                    1.0f, 0, colour, zWrite);
    }

    rc->DrawAct(x, y + j * 20, frameAct, frameSpr, action, 6, 1.0f, 0,
                colour, zWrite);
    for (i = 0; i <= width; i++)
        rc->DrawAct(x + i * 20 + 10, y + j * 20, frameAct, frameSpr, action,
                    7, 1.0f, 0, colour, zWrite);
    rc->DrawAct(x + i * 20, y + j * 20, frameAct, frameSpr, action, 8, 1.0f,
                0, colour, zWrite);

    if (style == 0)
        rc->DrawAct(x, y, frameAct, frameSpr, 3, 9, 1.0f, 0, colour, zWrite);

    if (style == 3)
    {
        alphaColor = (colour & 0x00FFFFFF)
                   | (((timeGetTime() - g_dialogTime) * 204 / 500 < 204
                       ? (timeGetTime() - g_dialogTime) * 204 / 500
                       : 204) << 24);
        rc->DrawAct(x + width * 20 / 2 + 15, y - 33, frameAct, frameSpr, 13,
                    0, 1.0f, 0, alphaColor, 1);
    }
}

// a dialog frame in action 7 (as DrawDialogFrame) that can
// hold a second, inset frame. With mode 0 every row is filled. Otherwise
// the fill (frame 4) is left out of the rows above the last `rows` rows
// (mode 2 still fills row 1), and DrawInsetFrame draws into that space,
// starting 20 pixels down (40 with mode 2).
void DrawPanelFrame(CRC* rc, int x, int y, int width, int height, int mode,
                    int rows, DWORD colour)
{
    int i;
    int j;
    int k;
    CActRes* frameAct;
    CSprRes* frameSpr;

    frameAct = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    frameSpr = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");

    rc->DrawAct(x, y, frameAct, frameSpr, 7, 0, 1.0f, 0, colour, 1);
    for (i = 0; i <= width; i++)
        rc->DrawAct(x + i * 20 + 10, y, frameAct, frameSpr, 7, 1, 1.0f, 0,
                    colour, 1);
    rc->DrawAct(x + i * 20, y, frameAct, frameSpr, 7, 2, 1.0f, 0, colour, 1);

    for (j = 1; j < height; j++)
    {
        rc->DrawAct(x, y + j * 20, frameAct, frameSpr, 7, 3, 1.0f, 0,
                    colour, 1);
        if (mode == 0 || height - rows <= j || (mode == 2 && j == 1))
        {
            for (k = 0; k <= width; k++)
                rc->DrawAct(x + k * 20 + 10, y + j * 20, frameAct, frameSpr,
                            7, 4, 1.0f, 0, colour, 1);
        }
        // The right edge uses i, still width + 1 from the top row.
        rc->DrawAct(x + i * 20, y + j * 20, frameAct, frameSpr, 7, 5, 1.0f,
                    0, colour, 1);
    }

    rc->DrawAct(x, y + j * 20, frameAct, frameSpr, 7, 6, 1.0f, 0, colour, 1);
    for (i = 0; i <= width; i++)
        rc->DrawAct(x + i * 20 + 10, y + j * 20, frameAct, frameSpr, 7, 7,
                    1.0f, 0, colour, 1);
    rc->DrawAct(x + i * 20, y + j * 20, frameAct, frameSpr, 7, 8, 1.0f, 0,
                colour, 1);

    if (mode != 0)
        DrawInsetFrame(rc, x + 10, mode == 2 ? y + 40 : y + 20, width - 1,
                       height - ((mode == 2 ? 3 : 2) + rows), 0, 0xEEFFFFFF);
}

// an inset frame in action 10 of system/dlgFrame with 20-pixel
// cells, width cells across and height rows. Only DrawPanelFrame calls
// it; the sixth argument is not used.
void DrawInsetFrame(CRC* rc, int x, int y, int width, int height, int unused,
                    DWORD colour)
{
    int action;
    int i;
    int j;
    int k;
    CActRes* frameAct;
    CSprRes* frameSpr;

    frameAct = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    frameSpr = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");
    action = 10;

    rc->DrawAct(x, y, frameAct, frameSpr, action, 0, 1.0f, 0, colour, 1);
    for (i = 1; i <= width; i++)
        rc->DrawAct(x + i * 20, y, frameAct, frameSpr, action, 1, 1.0f, 0,
                    colour, 1);
    rc->DrawAct(x + i * 20, y, frameAct, frameSpr, action, 2, 1.0f, 0,
                colour, 1);

    for (j = 1; j < height; j++)
    {
        rc->DrawAct(x, y + j * 20, frameAct, frameSpr, action, 3, 1.0f, 0,
                    colour, 1);
        for (k = 1; k <= width; k++)
            rc->DrawAct(x + k * 20, y + j * 20, frameAct, frameSpr, action,
                        4, 1.0f, 0, colour, 1);
        rc->DrawAct(x + k * 20, y + j * 20, frameAct, frameSpr, action, 5,
                    1.0f, 0, colour, 1);
    }

    rc->DrawAct(x, y + j * 20, frameAct, frameSpr, action, 6, 1.0f, 0,
                colour, 1);
    for (i = 1; i <= width; i++)
        rc->DrawAct(x + i * 20, y + j * 20, frameAct, frameSpr, action, 7,
                    1.0f, 0, colour, 1);
    rc->DrawAct(x + i * 20, y + j * 20, frameAct, frameSpr, action, 8, 1.0f,
                0, colour, 1);
}

// the highlight bar behind a selected line, action 11 of
// system/dlgFrame: a left end, width - 2 middle cells of 20 pixels and a
// right end. The colour argument is replaced by 0x55FFFFFF (white at a
// third opacity) before use.
void DrawSelectionBar(CRC* rc, int x, int y, int width, DWORD colour)
{
    int i;
    CActRes* frameAct;
    CSprRes* frameSpr;

    frameAct = (CActRes*)GetResMgr()->Get("system/dlgFrame.act");
    frameSpr = (CSprRes*)GetResMgr()->Get("system/dlgFrame.spr");
    colour = 0x55FFFFFF;

    rc->DrawAct(x, y, frameAct, frameSpr, 11, 0, 1.0f, 0, colour, 1);
    for (i = 1; i <= width - 2; i++)
        rc->DrawAct(x + i * 20, y, frameAct, frameSpr, 11, 1, 1.0f, 0,
                    colour, 1);
    rc->DrawAct(x + i * 20, y, frameAct, frameSpr, 11, 2, 1.0f, 0, colour,
                1);
}

// draw the bitmap resource `name` at (x, y) through the
// renderer's software blitters: plain when rgb is 0xFFFFFF, tinted
// otherwise. A missing (or non-bitmap) resource shows an error box.
void DrawBitmap(CRC* rc, int x, int y, const char* name, int scale, DWORD rgb)
{
    CBitmapRes* bmp = dynamic_cast<CBitmapRes*>(GetResMgr()->Get(name));
    char msg[256];

    if (bmp == 0)
    {
        sprintf(msg, "DrawBitmap : bitmap %s not found", name);
        ShowError(msg);
    }
    else if (rgb == 0xFFFFFF)
        rc->DrawBitmap(x, y, bmp, scale);
    else
        rc->DrawOpacityBitmap(x, y, bmp, rgb, scale);
}
