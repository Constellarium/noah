// UiHud.h - the free drawing helpers for fonts, frames and bitmaps.
//
// ui_hud.cpp was compiled with /Gr, so these functions are __fastcall:
// the first argument (mostly the render context) goes in ecx and the
// second in edx. DrawCursor, DrawCursorAct8, DrawMoreMark and
// DrawDialogFrame of the same file are declared in RC.h.

#ifndef ARC_UIHUD_H
#define ARC_UIHUD_H

class CRC;

void __fastcall DrawGradientBox(CRC* rc, int width, int height, int x, int y,
                                int hAlign, int vAlign, int unused1,
                                int unused2);                       // 0057D600
void __fastcall DrawFontText(CRC* rc, int x, int y, const char* text,
                             int secondSet);                        // 0057E0A4
int  __fastcall GetFontGlyph(int ch, int* yOffset);                 // 0057E203
void __fastcall DrawFontTextRight(CRC* rc, int x, int y, const char* text,
                                  int secondSet);                   // 0057E23F
int  __fastcall GetFontTextWidth(const char* text);                 // 0057E272
void __fastcall DrawFontNumber(CRC* rc, int x, int y, int value,
                               int set);                            // 0057E388
void __fastcall DrawFontNumberRight(CRC* rc, int x, int y, int value,
                                    int set);                       // 0057E448
void __fastcall DrawBattleNumber(CRC* rc, int x, int y, int value); // 0057E51F
void __fastcall DrawBattleDigits(CRC* rc, int x, int y, int value,
                                 int style);                        // 0057E611
void __fastcall DrawBattleDigitsRight(CRC* rc, int x, int y, int value,
                                      int style);                   // 0057E6DE
void __fastcall DrawSystemNumber(CRC* rc, int x, int y, int value,
                                 int set);                          // 0057E7EA
void __fastcall DrawSystemNumberRight(CRC* rc, int x, int y, int value,
                                      int set);                     // 0057E89C
void __fastcall DrawSystemText(CRC* rc, int x, int y, const char* text,
                               int set);                            // 0057E965
void __fastcall DrawSystemTextRight(CRC* rc, int x, int y,
                                    const char* text, int set);     // 0057EB9B
void __fastcall DrawBitmapText(CRC* rc, int x, int y, const char* text,
                               DWORD rgb);                          // 0057EC80
void __fastcall DrawBitmap(CRC* rc, int x, int y, const char* name,
                           int scale, DWORD rgb);                  // 00580168
void __fastcall DrawMessageFrame(CRC* rc, int x, int y, int width,
                                 int height, int style, DWORD colour,
                                 bool bubbles = true); // 0057F102
void __fastcall DrawTgaDialogBox(CRC* rc, int x, int y);       // 0057F4B0
void __fastcall DrawFrameRow(CRC* rc, int x, int y, int width, int style,
                             DWORD colour);                      // 0057F589
void __fastcall DrawPanelFrame(CRC* rc, int x, int y, int width, int height,
                               int mode, int rows, DWORD colour);  // 0057FAE8
void __fastcall DrawInsetFrame(CRC* rc, int x, int y, int width, int height,
                               int unused, DWORD colour);          // 0057FDE2
void __fastcall DrawSelectionBar(CRC* rc, int x, int y, int width,
                                 DWORD colour);                    // 0058007D

// timeGetTime() when the script dialogue box last opened or changed
// text. Owned by the RSA code.
extern DWORD g_dialogTime;

#endif // ARC_UIHUD_H
