// UIWidgets.h - the small widgets of the menu pages: icons, the tab
// strip, radio buttons, scroll bar, spin box and group box.
//
// The class names come from the RTTI records. The inline methods are
// written here because the page files instantiate them.

// UI.h comes before the guard: UI.h includes this file after UIObject,
// because UIMessage holds a UITextBox and UIZoomIcon buttons.
#include "UI.h"

#ifndef ARC_UIWIDGETS_H
#define ARC_UIWIDGETS_H

#include "Common.h"
#include <vector>

class CSprRes;
class CActRes;

// A picture button from a sprite (0x58 bytes). It shows
// action `action` of the sprite and, when it has one, a caption.
class UIIcon : public UIObject
{
public:
    UIIcon();                                   // 00602B0F
    virtual ~UIIcon() {}                        // inline COMDAT 0059D3F0
    // place the icon and load its sprite. `id` is reported
    // to the parent when the icon is clicked (-1: no report).
    void Setup(int x, int y, const char* act, const char* spr,
               int action, int frame, const char* label, int id);
    void RefreshFiles(const char* act, const char* spr);

    virtual void Draw3d(CRC* rc);               // 00602CBE
    virtual void OnLeftDown();                  // 00602C1D
    // Slots 10 and 11: highlight on, off.
    virtual void Select() { m_selected = 1; }   // 0059D360
    virtual void Deselect() { m_selected = 0; } // 0059D380
    int GetX() { return m_x; }                  // 006092E0
    int GetY() { return m_y; }                  // 005759E0 (shared)

protected:
    int         m_id;                           // +0x14 reported on a click
    int         m_x;                            // +0x18
    int         m_y;                            // +0x1C
    int         m_w;                            // +0x20 caption offset x
    int         m_h;                            // +0x24 caption offset y
    CSprRes*    m_spr;                          // +0x28
    CActRes*    m_act;                          // +0x2C
    int         m_action;                       // +0x30
    int         m_checked;                    // +0x34 frame drawn; suggested rename: m_iconFrame, but changed optimized builds
    std::string m_label;                        // +0x38
    int         m_frame;                        // +0x48 animation frame
    int         m_selected;                     // +0x4C
    int         m_kind;                         // +0x50 animation kind
    float       m_scale;                        // +0x54

public:
    // restart the zoom animation; `kind` 0 is the hover
    // pulse, 1 the pick.
    void Pulse(int kind) { m_frame = 0; m_kind = kind; }
};

// An icon that plays a short zoom when it is hovered or picked.
// The tab icons of every tab strip.
class UIZoomIcon : public UIIcon
{
public:
    // An explicit inline constructor: the original emits it right after
    // UICheckIcon's constructor, where its first use is, not at the end of
    // the object like a generated one.
    UIZoomIcon() {}                             // inline COMDAT 0059D340
    virtual ~UIZoomIcon() {}                    // inline COMDAT 0059D3D0
    virtual void Draw3d(CRC* rc);               // 00602D73
};

// A zoom icon with a check mark (45 x 13): the party
// members of the status tab, the Records / Options / Exit icons.
class UICheckIcon : public UIZoomIcon
{
public:
    UICheckIcon() { m_w = 0x2d; m_h = 0xd; }    // 0059D300
    virtual ~UICheckIcon() {}                   // inline COMDAT 0059D4F0
    virtual void Draw3d(CRC* rc);               // 00602E4A
    virtual void Select() { m_selected = 1; m_checked = 1; } // 0059D480
    virtual void Deselect() { m_selected = 0; m_checked = 0; } // 0059D4A0
};

// An icon that loops action 9 of its act while it is highlighted:
// the party member buttons of the shop status panel.
class UIAniIcon : public UIIcon
{
public:
    UIAniIcon();                                // 00602E9E
    virtual ~UIAniIcon() {}                     // inline COMDAT 00609060
    virtual void Draw3d(CRC* rc);               // 00602EDB

    // +0x58 the party slot; only the shop status panel makes these
    // (0x5C bytes) and sets it.
    int m_slot;
};

class UIPane;

// The base of the three tabs of the menu (0x34 bytes):
// a row of tab icons and the page that is shown.
class UITab : public UIObject
{
public:
    UITab();                                    // 006026A2
    virtual ~UITab();                           // 00602713

    virtual void Draw2d(CRC* rc);               // 00602767
    virtual void Draw3d(CRC* rc);               // 0060289E
    virtual void OnLeftDown();                  // 006028C0
    virtual void OnRightDown();                 // 006029E9
    virtual void OnHover();                     // 00602A05
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00602B02
    // Slot 10: show page `n`.
    virtual void Select(int n) { m_sel = n; }   // 0059D2E0
    int          GetSel() const { return m_sel; }

protected:
    int                      m_sel;             // +0x14 page shown
    UIPane*                  m_page;            // +0x18
    UIZoomIcon*              m_curTab;          // +0x1C picked tab icon
    UIZoomIcon*              m_hoverTab;        // +0x20
    std::vector<UIZoomIcon*> m_tabs;            // +0x24
};

// A radio button with a caption (0x38 bytes). Its code
// sits with the page code.
class UIRadioBtn : public UIObject
{
public:
    UIRadioBtn() { m_on = 0; }                  // 00598040
    virtual ~UIRadioBtn() {}                    // inline COMDAT 00598190
    virtual void Draw2d(CRC* rc);               // 0060447E
    virtual void Draw3d(CRC* rc);               // 006044BB
    virtual void OnLeftDown();                  // 00604406
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00604516

    // place the button; `id` is the value the group box
    // reports.
    friend class UIOptionPane;
    friend class UIGroupBox;
    void Setup(int x, int y, std::string caption, int id, int checked)
    {
        m_x = x;
        m_y = y;
        m_caption = caption;
        m_id = id;
        m_value = checked;
    }
    void Check() { m_on = 1; }                  // 00598140

protected:
    int         m_x;                            // +0x14
    int         m_y;                            // +0x18
    int         m_id;                           // +0x1C
    int         m_value;                        // +0x20
    std::string m_caption;                      // +0x24
    int         m_on;                           // +0x34
};

// A scroll bar (0x44 bytes).
class UIScrollBar : public UIObject
{
public:
    UIScrollBar();                              // 00602F85
    virtual ~UIScrollBar() {}                   // inline COMDAT 006090B0
    virtual void Draw3d(CRC* rc);               // 006030B4
    virtual void OnLeftDown();                  // 0060358C
    virtual void OnLeftUp();                    // 006038DD
    virtual void OnHover();                     // 0060390C
    virtual void OnWheel();                     // 006034F9

    // place the bar; `horiz` 1 is horizontal.
    void Setup(int x, int y, int length, int horiz, int always);
    void MoveTo(int x, int y);
    void SetRange(int max);                     // 00603079
    // the thumb offset in pixels from the top (left) arrow.
    int  ThumbPos();
    // a pixel offset along a horizontal / vertical
    // bar back to a position (the two bodies are the same).
    int  PosFromX(int px);
    int  PosFromY(int py);

    // move the thumb to `pos`, meant to be clamped to
    // BUG-UI-007: scroll bar clamp tested the old m_pos instead of the new pos.
    void SetPos(int pos)
    {
        m_pos = pos < 0 ? 0 : (pos < m_max ? pos : m_max);
    }
    void ResetPos() { m_pos = 0; }              // 00609100
    void SetStep(int step) { m_step = step; }   // 005FB4B0

protected:
    int  m_on;                                  // +0x14 set up
    int  m_step;                                // +0x18 pixels a line (20)
    int  m_x;                                   // +0x1C
    int  m_y;                                   // +0x20
    int  m_len;                                 // +0x24 track length
    int  m_up;                                  // +0x28 top/left arrow frame
    int  m_down;                                // +0x2C bottom/right arrow frame
    int  m_thumb;                               // +0x30 thumb frame (2 = dragged)
    int  m_horiz;                               // +0x34
    int  m_always;                              // +0x38 drawn without a range
    int  m_pos;                                 // +0x3C
    int  m_max;                                 // +0x40
};

// A number box with arrows (0x28 bytes).
class UISpin : public UIObject
{
public:
    virtual ~UISpin() {}                        // inline COMDAT 0059D720
    virtual void Draw2d(CRC* rc);               // 00604317
    virtual void Draw3d(CRC* rc);               // 00604163
    virtual void OnLeftDown();                  // 00604023
    virtual void OnLeftUp();                    // 00604158
    virtual void OnHover();                     // 00604018
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 006043D0

    // place the box; the value runs from 0 to `max`.
    void Setup(int x, int y, int width, int max);
    void MoveTo(int x, int y);
    int  Get() { return m_value; }              // 0059D670
    void Set(int value) { m_value = value; }    // 0059D690

protected:
    int  m_x;                                   // +0x14 left arrow
    int  m_y;                                   // +0x18
    int  m_w;                                   // +0x1C right arrow offset
    int  m_max;                                 // +0x20
    int  m_value;                               // +0x24 1..m_max
};

// A frame around radio buttons (0x28 bytes). It
// reports the id of the checked radio.
class UIGroupBox : public UIObject
{
public:
    virtual ~UIGroupBox() {}                    // inline COMDAT 0059D790
    virtual void Draw2d(CRC* rc);               // 00603E8E
    virtual void Draw3d(CRC* rc);               // 00603E23
    virtual void OnLeftDown();                  // 00603D59
    virtual void OnLeftUp();                    // 00603DBE
    virtual void OnHover();                     // 00603CF4
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00603EF9

    void Setup(int x, int y, int w, int h);     // 00603C31
    void MoveChildrenTo(int x, int y);
    void Select(int id);                        // 00603C62
    // The same bytes as UISpin::Get; the linker kept one copy.
    int  Get() { return m_sel; }

protected:
    int  m_x;                                   // +0x14
    int  m_y;                                   // +0x18
    int  m_h;                                   // +0x1C
    int  m_w;                                   // +0x20
    int  m_sel;                                 // +0x24
};

// The close button of the menu and shop screens (0x2C
// bytes; the constructor and destructor are inline, their
// copies sit in the page files). Releasing the mouse on it sends code
// 0x17 with a = 5 to the parent and closes the desktop.
class UICloseSession : public UIObject
{
public:
    UICloseSession() { m_pressed = 0; m_visible = 1; }   // 005985E0
    virtual ~UICloseSession() {}                // inline COMDAT 00598650
    void Setup(int left, int top, int right, int bottom, int visible); // 006082C9
    virtual void Draw3d(CRC* rc);               // 00608303
    virtual void OnLeftDown();                  // 0060845E
    virtual void OnLeftUp();                    // 006084C3

protected:
    int m_visible;                              // +0x14
    int m_left;                                 // +0x18
    int m_top;                                  // +0x1C
    int m_right;                                // +0x20
    int m_bottom;                               // +0x24
    int m_pressed;                              // +0x28
};

// The layout of a panel, filled in by the screen constructors and given
// to UIPanel::Setup by value (the copy constructor is
// the assignment). Note the
// order: left, right, top, bottom.
struct UIPanelDesc
{
    int         m_left;                         // +0x00
    int         m_right;                        // +0x04
    int         m_top;                          // +0x08
    int         m_bottom;                       // +0x0C
    int         m_titled;                       // +0x10 title row, frame style 2
    int         m_framed;                       // +0x14 frame style 1
    int         m_rows;                         // +0x18 status rows at the bottom
    std::string m_title;                        // +0x1C
};

// A framed box inside the shop, item box, party and save screens
// (0x4C bytes; constructor and destructor declared inline). The mouse
// slots and Notify go to every child. The
// constructor is an explicit empty inline: in shop_3 the original writes
// the UIPanelDesc constructor after ~UIPanel and before
// ~UIPanelDesc, which only happens when UIPanel's constructor
// is not compiler-made.
class UIPanel : public UIObject
{
public:
    UIPanel() {}                                // inline COMDAT 005FB150
    virtual ~UIPanel() {}                       // inline COMDAT 005FB1E0
    // take the layout; `animate` makes the frame able to grow
    // in over eight frames (only once m_opened and m_step are cleared).
    void Setup(UIPanelDesc desc, int animate);
    RECT InnerRect();                           // 006085D6
    int  Width() { return m_desc.m_right - m_desc.m_left; }   // 005FB420
    int  Height() { return m_desc.m_bottom - m_desc.m_top; }  // 005FB440

    virtual void Draw2d(CRC* rc);               // 00608846
    virtual void Draw3d(CRC* rc);               // 0060867B
    virtual void OnLeftDown();                  // 0060894F
    virtual void OnRightDown();                 // 00608A19
    virtual void OnLeftUp();                    // 006089B4
    virtual void OnRightUp();                   // 00608A7E
    virtual void OnHover();                     // 006088EA
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00608AE3

protected:
    UIPanelDesc m_desc;                         // +0x14
    int         m_animate;                      // +0x40
    int         m_opened;                       // +0x44
    int         m_step;                         // +0x48 0 to 8
};

// cut a name to about `len` bytes, keeping two-byte characters
// whole, and end it with "...".
std::string __fastcall CutName(std::string s, int len);

// A list of rows, one or more columns wide, with a scroll bar on the
// right (0xAC bytes). Each row holds a text, a second
// string (the bitmap name of its icon), a number and a colour flag.
// UIShopBox, UISaveBox, UIMagicBox and UISkillBox reuse most of its slots.
class UIListBox : public UIObject
{
public:
    UIListBox();                                // 006045B4
    UIListBox(RECT rc);                         // 0060465A
    virtual ~UIListBox();                       // 00604732
    virtual void Draw2d(CRC* rc);               // 00605076
    virtual void Draw3d(CRC* rc);               // 006056A0
    virtual void OnLeftDown();                  // 006057B8
    virtual void OnRightDown();                 // 0060589F
    virtual void OnLeftUp();                    // 00605883
    // Slot 6: an empty override of its own, separate from UIObject's
    // empty slot.
    virtual void OnRightUp() {}
    virtual void OnHover();                     // 00605949
    virtual void OnWheel();                     // 00604E1A
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00604E8D

    // `cols` columns, text `xoff` pixels right of the column,
    // `showNum` draws the number right-aligned, `icon` the row's bitmap.
    void Setup(RECT rc, int cols, int xoff, int showNum, int icon);
    // append a row; the text is a message key (Translate).
    void Add(std::string text, std::string icon, int num, int flag);
    void Remove(int i);                         // 00604B4D
    void Clear();                               // 00604C48
    int  HitTest();                             // 00604D2D: row under the cursor
    void ScrollTo(int i);                       // 00604F9C
    int  GetFirst();                            // 00605065

    int  HasRows() { return m_count != 0; }     // 00597EC0 (shared)
    int  HasSel() { return m_sel != -1; }       // 00597FC0
    int  GetSel() { return m_sel; }             // 00597FE0
    int  HasHover() { return m_hover != -1; }   // 00598000
    int  GetHover() { return m_hover; }         // 00598020
    int  GetFlag(int i) { return m_flags[i]; }  // 005981F0: the row's grey flag
    int  InnerW() { return m_ir - m_il; }       // 00597EE0 (shared)
    int  InnerH() { return m_ib - m_it; }       // 005FB4D0 (shared)
    // The save lists: row height `h`, the page and the
    // scroll bar step follow.
    void SetRowH(int h)
    {
        m_rowH = h;
        m_vis = InnerH() / m_rowH * m_cols0;
        m_bar->SetStep(h);
    }

protected:
    int  m_left;                                // +0x14
    int  m_right;                               // +0x18
    int  m_top;                                 // +0x1C
    int  m_bottom;                              // +0x20
    int  m_mx;                                  // +0x24 margin (7)
    int  m_my;                                  // +0x28 margin (7)
    int  m_cols0;                               // +0x2C
    int  m_rowH;                                // +0x30 (20)
    int  m_xoff;                                // +0x34
    int  m_showNum;                             // +0x38
    int  m_icon;                                // +0x3C
    UIScrollBar* m_bar;                         // +0x40
    int  m_il;                                  // +0x44 inner rectangle
    int  m_it;                                  // +0x48
    int  m_ir;                                  // +0x4C
    int  m_ib;                                  // +0x50
    int  m_count;                               // +0x54
    int  m_vis;                                 // +0x58 cells on a page
    int  m_first;                               // +0x5C first visible cell
    int  m_cols;                                // +0x60
    int  m_sel;                                 // +0x64
    int  m_hover;                               // +0x68
    std::vector<std::string> m_text;            // +0x6C
    std::vector<std::string> m_icons;           // +0x7C
    std::vector<int> m_nums;                    // +0x8C
    std::vector<int> m_flags;                   // +0x9C
};

// A read-only text box with a scroll bar on the right
// (0x48 bytes). The text is wrapped into lines that fit the box; an "&n"
// in the text starts a new line. Draw2d prints the visible lines with
// DrawStringInv; the mouse slots go to the scroll bar.
class UITextBox : public UIObject
{
public:
    UITextBox();                                // 006059CB
    UITextBox(RECT rc);                         // 00605AAD
    virtual ~UITextBox();                       // 00605A32
    virtual void Draw2d(CRC* rc);               // 006063DD
    virtual void Draw3d(CRC* rc);               // 006064DC
    virtual void OnLeftDown();                  // 006064FE
    virtual void OnLeftUp();                    // 0060651A
    virtual void OnHover();                     // 00606536
    virtual void OnWheel();                     // 006062E9
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0060635C

    void Setup(RECT rc);                        // 00605B3E
    // append a paragraph (after an empty "&n" line when the box
    // already has text), wrapping at spaces.
    void AddText(std::string text);
    // append text, wrapping wherever the line is full; a "\r"
    // only counts at the start.
    void AddRaw(std::string& text);
    int  HasLines();                            // 00606278
    void Clear();                               // 0060629B

    int  Height() { return m_rc.bottom - m_rc.top; }  // 00609150
    int  Width() { return m_rc.right - m_rc.left; }   // 00609170

protected:
    UIScrollBar* m_bar;                         // +0x14
    RECT m_rc;                                  // +0x18
    int  m_lineH;                               // +0x28 (20)
    int  m_vis;                                 // +0x2C lines on a page
    int  m_count;                               // +0x30
    int  m_first;                               // +0x34 first visible line
    std::vector<std::string> m_lines;           // +0x38
};

// A bitmap resource drawn at a fixed place (0x34 bytes).
// The colour 0xFFFFFF means "not tinted". The setters are inline; their
// copies come from the page files.
class UIBitmap : public UIObject
{
public:
    UIBitmap();                                 // 00606552
    virtual ~UIBitmap() {}                      // inline COMDAT 006091D0
    UIBitmap(const char* name, int x, int y, int scale); // 006065B9
    virtual void Draw2d(CRC* rc);               // 00606641
    // An empty inline override: the linker merged it with the other
    // empty Draw3d/Draw2d slots, so every such slot points there.
    virtual void Draw3d(CRC* rc) {}

    void SetBitmap(const char* name, int scale, int color)  // 00598250
    {
        m_name = name;
        m_scale = scale;
        m_color = color;
    }
    void SetPos(int x, int y)                   // 00598280
    {
        m_x = x;
        m_y = y;
    }
    void Clear()                                // 005982A0
    {
        m_name = "";
        m_scale = 1;
    }

protected:
    std::string m_name;                         // +0x14
    int  m_color;                               // +0x24
    int  m_x;                                   // +0x28
    int  m_y;                                   // +0x2C
    int  m_scale;                               // +0x30
};

// A page title: a heading in the bitmap font and a line of plain text
// below it made of two strings (0x4C bytes).
class UITitle : public UIObject
{
public:
    UITitle();                                  // 006066D5
    virtual ~UITitle() {}                       // inline COMDAT 00609260
    UITitle(int x, int y);                      // 00606758
    virtual void Draw2d(CRC* rc);               // 006067FE
    virtual void Draw3d(CRC* rc);               // 006067F1 (empty)

    void SetText(const char* title, const char* text1, const char* text2) // 005982D0
    {
        m_title = title;
        m_text1 = text1;
        m_text2 = text2;
    }
    void SetPos(int x, int y)                   // 00598310
    {
        m_x = x;
        m_y = y;
    }
    void Clear()                                // 00598330
    {
        m_title = "";
        m_text1 = "";
        m_text2 = "";
    }

protected:
    std::string m_title;                        // +0x14
    std::string m_text1;                        // +0x24
    std::string m_text2;                        // +0x34
    int  m_x;                                   // +0x44
    int  m_y;                                   // +0x48
};

#endif // ARC_UIWIDGETS_H
