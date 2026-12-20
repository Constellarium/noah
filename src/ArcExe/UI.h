// UI.h - UIObject, the base of every menu widget, and UIDesktop, the
// screen that owns them.
//
// The class names come from the RTTI records. Only the interface that
// the menu and shop states call is declared here.

#ifndef ARC_UI_H
#define ARC_UI_H

#include "Common.h"
#include <list>
#include <stack>

class CRC;
class UITab;
class UIStatusTab;
class UIDiaryTab;
class UITacticsTab;
class UIStatusBar;

// The base widget. A widget has a list of children and
// a parent; a container forwards each call below to its children.
class UIObject
{
public:
    UIObject();                                 // 00601DA0
    virtual ~UIObject();                        // 00601DD2, slot 0 via 00608C40

    // The base slots are empty inline functions (the linker merged them
    // with other empty functions).
    virtual void Draw2d(CRC* rc) {}             // slot 1: back buffer locked
    virtual void Draw3d(CRC* rc) {}             // slot 2: inside BeginScene
    virtual void OnLeftDown() {}                // slot 3
    virtual void OnRightDown() {}               // slot 4
    virtual void OnLeftUp() {}                  // slot 5
    virtual void OnRightUp() {}                 // slot 6
    virtual void OnHover() {}                   // slot 7: every frame
    virtual void OnWheel();                     // slot 8: 0060207A, to every child
    // Slot 9: a child reports to its parent. Code 0xC means "build your
    // children".
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b) {}

    void AddChild(UIObject* child);             // 00601E26
    void RemoveChild(UIObject* child);          // 00601E4B: delete one child
    void DeleteAll();                           // 00601EEE: delete the subtree
    // Take the mouse (g_desktop->m_capture) and give
    // it back to the previous owner on the capture stack.
    void SetCapture();
    void ReleaseCapture();

protected:
    std::list<UIObject*> m_children;           // +0x04
    UIObject* m_parent;                         // +0x10
};

#include "UIWidgets.h"

// The four widgets that UIDesktop builds into itself. The "is open"
// getters are inline functions that the linker merged with other
// getters of the same offset.

// One entry of a UIMenu (0x20 bytes). The compiler-made constructor
// was folded with the MacroRes record's.
struct UIMenuItem
{
    std::string m_text;                         // +0x00
    int m_id;                                   // +0x10 Notify code
    int m_row;                                  // +0x14 Notify a
    int m_arg;                                  // +0x18 Notify b
    int m_enabled;                              // +0x1C
};

// The popup menu. The destructor is inline and clears the rows.
class UIMenu : public UIObject
{
public:
    UIMenu();
    virtual ~UIMenu() { Clear(); }              // inline COMDAT 00608C70
    int IsOpen() { return m_open; }             // 00580DF0 (shared)

    virtual void Draw2d(CRC* rc);               // 00606C39
    virtual void Draw3d(CRC* rc);               // 00606BF7
    virtual void OnLeftDown();                  // 00606DB2
    virtual void OnRightDown();                 // 00606D81
    // Slot 10: open the menu at (x, y) on the screen; the
    // picked row's id is reported to `owner` with Notify.
    virtual void Open(int x, int y, UIObject* owner);
    // Slot 11: the row under the mouse, or -1.
    virtual int HitTest();

    // Remove every row (an inline function).
    void Clear() { m_count = 0; }
    // Add a row with the text and the id that Notify reports.
    // `row` and `arg` come back to the owner as the third and fourth
    // Notify arguments (the party slot in UIStatusTab, the list row in
    // the item pages). Every caller passes (0, 1) for the last two.
    void AddItem(const char* text, int id, int row, int arg, int enabled);
    // Open or close; takes or releases the mouse.
    void SetOpen(int open);

protected:
    UIObject*  m_owner;                         // +0x14
    int        m_count;                         // +0x18 number of rows
    int        m_width;                         // +0x1C in 20-pixel cells
    int        m_height;                        // +0x20 rows shown
    int        m_x;                             // +0x24
    int        m_y;                             // +0x28
    int        m_open;                          // +0x2C
    UIMenuItem m_items[10];                     // +0x30
};

// The party member popup. The constructor and destructor are inline.
class UIPlayerMenu : public UIMenu
{
public:
    UIPlayerMenu() { m_a = -1; m_b = -1; }      // inline COMDAT 00608D30
    virtual ~UIPlayerMenu() {}                  // inline COMDAT 00608D70
    virtual void Draw2d(CRC* rc);               // 00606F6A
    virtual void Draw3d(CRC* rc);               // 00606F77
    virtual void OnLeftDown();                  // 00607105
    virtual void Open(int x, int y, UIObject* owner);   // 00606E6B
    virtual int HitTest();                      // 00606EE1
    // The first two Notify arguments of the choice.
    void SetArgs(int a, int b);

protected:
    int m_a;                                    // +0x170
    int m_b;                                    // +0x174
};
// The tactics popup. The constructor and destructor are inline.
// The original's constructor sits where it is first used,
// right after UIPlayerMenu's members, so it is an explicit empty inline (a
// compiler-made one would be written at the end of the object) and this
// class is defined after UIPlayerMenu.
class UITacticsMenu : public UIMenu
{
public:
    UITacticsMenu() {}                          // inline COMDAT 00608DC0
    virtual ~UITacticsMenu() {}                 // inline COMDAT 00608DE0
    virtual void Draw2d(CRC* rc);               // 0060737B
    virtual void Draw3d(CRC* rc);               // 0060724A
    virtual void OnLeftDown();                  // 00607438
    virtual int HitTest();                      // 006073B5
    // Open at (x, y) for character `ch`.
    void Open(int x, int y, int ch, UIObject* owner);

protected:
    int m_char;                                 // +0x170
    int m_bands[4];                             // +0x174 HP bands, 76 % and more first
};


// The answer a message box sends (+0x68 of UIMessage): its constructor
// is compiler-made and folded with other constructors of the same body.
struct UIMessageReply
{
    std::string m_text;                         // +0x00 the message
    int         m_code;                         // +0x10 Notify code to the owner
    int         m_a;                            // +0x14
    int         m_b;                            // +0x18
};

// The message box with OK / YES / NO / CANCEL buttons (0x1A4 bytes;
// the destructor is inline). `kind` 0 shows OK, 1 YES / NO, 2 OK /
// CANCEL. Picking OK or YES sends the reply to the owner.
class UIMessage : public UIObject
{
public:
    UIMessage();                                // 00607592
    virtual ~UIMessage() { ResetReply(); }      // inline COMDAT 00608E30
    // Called only by the destructor: empty the
    // reply text.
    void ResetReply() { m_reply.m_text = ""; }
    int IsShown() { return m_shown; }           // 00580E10
    void SetShown(int show);                    // 00607657
    // The button under the mouse: 0 the first, 1 the second
    // (NO or CANCEL), -1 none.
    int ButtonAt();

    virtual void Draw2d(CRC* rc);               // 0060790C
    virtual void Draw3d(CRC* rc);               // 006077F4
    virtual void OnRightDown();                 // 00607938
    virtual void OnLeftDown();                  // 00607A42
    virtual void OnHover();                     // 00607AFF
    virtual void OnWheel();                     // 00607CF1
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0060822E

    // Open the box of style `kind` at (x, y) for `owner`,
    // sized to the text set by SetText.
    void Show(UIObject* owner, int kind, int x, int y);
    // Open the big empty box (560 x 360 at 40, 40) with an OK
    // button; the text comes from AddLine. `kind`, `x` and `y` are
    // overwritten.
    void ShowLarge(UIObject* owner, int kind, int x, int y);
    void AddLine(std::string& text);      // 00608195
    // Set the text and the reply: OK / YES sends
    // Notify(this, code, a, b) to `owner`.
    void SetText(std::string text, UIObject* owner, int code, int a, int b);
    int TakeResult();                           // 006082A6: 1 after OK / YES

protected:
    UIObject*      m_owner;                     // +0x14
    int            m_result;                    // +0x18
    int            m_pressed;                   // +0x1C button picked, -1
    UITextBox      m_textBox;                   // +0x20
    UIMessageReply m_reply;                     // +0x68
    int            m_width;                     // +0x84 in 20-pixel cells
    int            m_height;                    // +0x88
    int            m_x;                         // +0x8C
    int            m_y;                         // +0x90
    int            m_kind;                      // +0x94
    UIZoomIcon     m_buttons[3];                // +0x98 OK/YES, NO, CANCEL
    int            m_shown;                     // +0x1A0
};

// The screen of the in-game menu and of the shop (0x660 bytes). Slots 1
// to 9 forward to the children.
class UIDesktop : public UIObject
{
public:
    UIDesktop();                                // 006020DF
    virtual ~UIDesktop() {}                     // inline COMDAT 00608F40, deleting 00608F10

    void Close();                               // 006021BC: m_open = 0
    virtual void Draw2d(CRC* rc);               // 006021D4
    virtual void Draw3d(CRC* rc);               // 0060223F
    // Slots 3 to 8 go to the capturing widget only, when there is one.
    virtual void OnHover();                     // 006022AA
    virtual void OnLeftDown();                  // 00602334
    virtual void OnLeftUp();                    // 006023BE
    virtual void OnRightDown();                 // 00602448
    virtual void OnRightUp();                   // 006024D2
    virtual void OnWheel();                     // 0060255C
    // Codes 0, 1 and 2 are a mode switch (kept in m_mode).
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b);

public:
    UIMenu        m_menu;                       // +0x014
    UITacticsMenu m_tacticsMenu;                // +0x184
    UIPlayerMenu  m_playerMenu;                 // +0x308
    UIMessage     m_message;                    // +0x480
    UIObject*     m_capture;                    // +0x624 the widget that owns the mouse
    std::stack<UIObject*> m_capStack;           // +0x628 (a std::deque)
    // +0x658: cleared by the close button. The menu and the
    // shop leave their state when it is 0.
    int           m_open;
    int           m_mode;                       // +0x65C last mode broadcast
};

// The in-game menu itself (0x2C bytes): the tab strip with the item,
// status, magic and other pages.
class UIItemMode : public UIObject
{
public:
    UIItemMode();                               // 005974EA
    virtual ~UIItemMode();                      // 0059763A
    virtual void Draw2d(CRC* rc);               // 005977BE
    virtual void Draw3d(CRC* rc);               // 005978B3
    virtual void OnLeftDown();                  // 00597A34
    virtual void OnRightDown();                 // 00597BE5
    virtual void OnLeftUp();                    // 00597B6F
    virtual void OnRightUp();                   // 00597C5B
    virtual void OnHover();                     // 00597948
    virtual void OnWheel();                     // 005979BE
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00597CD1
    void Select(int n);                         // 00597761
    int           GetTab() const        { return m_tab; }
    UIStatusTab*  GetStatusTab() const  { return m_statusTab; }
    UIDiaryTab*   GetDiaryTab() const   { return m_diaryTab; }
    UITacticsTab* GetTacticsTab() const { return m_tacticsTab; }

protected:
    int           m_tab;                        // +0x14 shown tab, 0-2
    UIStatusBar*  m_statusBar;                  // +0x18
    UIStatusTab*  m_statusTab;                  // +0x1C
    UIDiaryTab*   m_diaryTab;                   // +0x20
    UITacticsTab* m_tacticsTab;                 // +0x24
    UITab*        m_cur;                        // +0x28 the shown tab
};

// The top-left corner of the 640 x 480 UI area on the screen. Every
// widget adds it to its layout constants.
extern int g_uiLeft;                            // 00E45E2C
extern int g_uiTop;                             // 00E45E28
// The screen of the open menu or shop (set by its constructor).
extern UIDesktop* g_desktop;                    // 00E45E24
// The character whose pages the menu shows (set by UIStatusTab).
struct CCharRecord;
extern CCharRecord* g_curChar;                  // 00E45E30
// The blink of the tactics popup: a frame counter and the toggle.
extern int g_tacticsTick;                       // 00E45E34
extern int g_msgHover;                          // 00E45E20 last hovered button
extern int g_msgTick;                           // 00E45E3C
extern int g_tacticsBlink;                      // 00E45E38

#if !defined(ARC_FAMILY_2001)
// The translation of a menu text. The Korean strings in the
// code are keys; the function returns the line with the same number
// from message_jp.txt, in a shared buffer.
char* __fastcall Translate(const char* key);

// Read both message files (Korean keys, Japanese lines) into
// the two tables Translate walks. Called once by WinMain.
void __fastcall LoadMessages(const char* keyFile, const char* textFile);
#endif

// Count the <%word%> tags in a line, and return the
// word of tag `index`. Used by the book reader and the script text.
int __fastcall CountTags(const char* text);
std::string __fastcall GetTag(const char* text, int index);

// Line helpers for a raw, '\r'-terminated buffer. Nothing calls them.
#if !defined(ARC_FAMILY_2001)
int __fastcall MatchLine(const char* line, const char* key);
unsigned short __fastcall CopyLine(const char* line, char* out);
#endif

#endif // ARC_UI_H
