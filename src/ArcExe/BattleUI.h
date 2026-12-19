// BattleUI.h - the battle command menu widgets (BICaption and the
// classes derived from it).
//
// The class names come from RTTI. The code is in battle_ui.cpp.

#ifndef ARC_BATTLEUI_H
#define ARC_BATTLEUI_H

#pragma warning(disable : 4786)
#include <list>
#include <map>
#include <string>

class CRC;
class BIMenu;
class BIMenuList;
class BIMenuTab;
// Cut a name to about `len` bytes, keeping
// two-byte characters whole, and end it with "...".
std::string __fastcall CutName(std::string s, int len);

class BIStatusBox;
class BIEquipStatusBox;

// A node of the widget tree. The slots are the input events the desktop
// sends. The base defaults are inline.
class BICaption
{
public:
    BICaption();                                    // 0056EEDF
    ~BICaption();                                   // 0056EF25

    virtual void Draw(CRC* rc) {}                   // slot 0
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c) {}     // slot 1
    virtual void OnHotkey() {}                      // slot 2
    virtual void OnConfirm() {}                     // slot 3: button 4
    virtual void OnSlot4() {}                       // slot 4
    virtual void OnBack() {}                        // slot 5: button 1
    virtual void OnNext() {}                        // slot 6: button 2
    virtual void OnUp() {}                          // slot 7: button 0
    virtual void OnDown() {}                        // slot 8: button 3
    virtual void OnClick() { m_active = 1; }        // slot 9
    virtual void OnSlot10() { m_active = 1; }       // slot 10
    virtual void OnSlot11() { m_active = 1; }       // slot 11
    virtual void OnSlot12() { m_active = 1; }       // slot 12
    virtual void OnMouseMove() { m_active = 1; }    // slot 13
    virtual void OnDrag() { m_active = 1; }         // slot 14
    virtual void OnSlot15() { m_active = 1; }       // slot 15
    virtual void Deactivate() { m_active = 0; }     // slot 16
    virtual void OnHover() { if (m_active == 0) m_active = 1; } // slot 17
    virtual void OnWheel() {}                       // slot 18
    virtual void Layout() {}                        // slot 19
    virtual void Pump() {}                          // slot 20

    void DrawTree(CRC* rc);                         // 0056EF79
    void AddChild(BICaption* child);                // 0056EFEA
    void AddChildBack(BICaption* child);           // 0056F00F
    void RemoveChild(BICaption* child);             // 0056F034
    void DeleteAll();                               // 0056F0FA
    void DeleteAllExcept(BICaption* keep);          // 0056F1C6
    void GetAbsPos(int* x, int* y);                 // 0056F294
    // Fills menu from the menu table; this only locates the desktop.
    void BuildMenu(BIMenu* menu, int id, BIMenuTab* tabBar); // 0056F2F3
    void NotifyAll(BICaption* sender, int code,
                   int a, int b, int c);            // 0056FD76
    void SetCapture(BICaption* node);               // 0056FE14
    void DeactivateChildren(BICaption* except);     // 0056FE69

    BICaption* m_parent;                // +0x04
    BICaption* m_capture;               // +0x08 only used at the root
    int  m_x;                           // +0x0C relative to the parent
    int  m_y;                           // +0x10
    int  m_width;                       // +0x14
    int  m_height;                      // +0x18
    int  m_active;                      // +0x1C
    std::list<BICaption*> m_children;   // +0x20
};

// The root (0x58 bytes); one global, g_battleDesk.
class BICaptionDeskTop : public BICaption
{
public:
    BICaptionDeskTop();                             // 0056FEDF
    ~BICaptionDeskTop();                            // 0056FF5E

    virtual void Draw(CRC* rc);                     // 0057029A
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00570ED6
    virtual void Layout();                          // 0056FFEB
    virtual void Pump();                            // 005702A7

    void OpenMenu(int menuId);                      // 005700F1

    int  m_mouseMode;                   // +0x2C
    int  m_menuX;                       // +0x30 where the next top menu opens
    int  m_menuY;                       // +0x34
    int  m_itemTab;                     // +0x38 last tab of menus 19-22
    int  m_equipTab;                    // +0x3C last tab of menus 14-17
    int  m_magicTab;                    // +0x40 last tab of menus 9-12
    BIStatusBox* m_statusBox;           // +0x44 the help line
    std::map<BICaption*, int> m_queue;  // +0x48 deferred notifications
};

// One menu window (0x4C bytes).
class BIMenu : public BICaption
{
public:
    BIMenu();                                       // 00571569
    ~BIMenu();                                      // 005715CE

    virtual void Draw(CRC* rc);                     // 00571E3F
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00571F5E
    virtual void OnHotkey();                        // 00571673
    virtual void OnConfirm();                       // 005715F5
    virtual void OnBack();                          // 005716F0
    virtual void OnNext();                          // 0057176E
    virtual void OnUp();                            // 00571A1E
    virtual void OnDown();                          // 00571976
    virtual void OnClick();                         // 00571AC3
    virtual void OnMouseMove();                     // 00571B9C
    virtual void Deactivate();                      // 00571CC1
    virtual void OnHover();                         // 00571CD6
    virtual void OnWheel();                         // 00571DB8
    virtual void Layout();                          // 005715EA

    void RefreshRows();                             // 00571EEF

    int  m_rowCount;                    // +0x2C
    int  m_cursor;                      // +0x30
    int  m_scroll;                      // +0x34 first visible row
    int  m_hotkeys;                     // +0x38 hotkeys only when set
    BIMenuList* m_opener;               // +0x3C the row that opened it
    BIMenuTab*  m_tabBar;               // +0x40
    int  m_pendingId;                   // +0x44 -1 = none
    int  m_menuId;                      // +0x48
};

// One row of a menu (0x9C bytes).
class BIMenuList : public BICaption
{
public:
    BIMenuList();                                   // 0057210C
    ~BIMenuList();                                  // 0057215C

    virtual void Draw(CRC* rc);                     // 00572BE9
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00572F35
    virtual void OnHotkey();                        // 00572178
    virtual void OnConfirm();                       // 00572444
    virtual void OnBack();                          // 005724BE
    virtual void OnNext();                          // 0057250C
    virtual void OnUp();                            // 0057257F
    virtual void OnDown();                          // 005727B7
    virtual void OnClick();                         // 005727CA
    virtual void OnMouseMove();                     // 00572A8E
    virtual void Deactivate();                      // 00572B25
    virtual void OnHover();                         // 0057284E
    virtual void Layout();                          // 00573249

    char m_text[0x50];                  // +0x2C label
    int  m_highlight;                   // +0x7C 0 off, 1 on, 2 on but disabled
    int  m_disabled;                    // +0x80
    int  m_kind;                        // +0x84 see MenuTable.h
    char m_hotkey;                      // +0x88 virtual key
    char m_pad89[3];
    int  m_index;                       // +0x8C
    int  m_submenu;                     // +0x90 -1 = none
    BIMenu* m_open;                     // +0x94 the open submenu
    BIEquipStatusBox* m_preview;        // +0x98
};

// The scroll bar of a menu (0x38 bytes).
class BIMenuScrollBar : public BICaption
{
public:
    BIMenuScrollBar();                              // 00573254
    ~BIMenuScrollBar();                             // 00573291

    virtual void Draw(CRC* rc);                     // 00573748
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 0057396C
    virtual void OnUp();                            // 005732B8
    virtual void OnDown();                          // 00573333
    virtual void OnClick();                         // 005735ED
    virtual void OnMouseMove();                     // 005735D8
    virtual void OnDrag();                          // 00573497
    virtual void Deactivate();                      // 005733AC
    virtual void OnHover();                         // 005733DF
    virtual void OnWheel();                         // 00573540
    virtual void Layout();                          // 005732AD

    int  m_upState;                     // +0x2C 0 hover, 1 pressed, 2 normal
    int  m_downState;                   // +0x30
    int  m_thumbState;                  // +0x34
};

// The tab bar of a list menu (0x44 bytes).
class BIMenuTab : public BICaption
{
public:
    BIMenuTab();                                    // 00573979
    ~BIMenuTab();                                   // 005739CA

    virtual void Draw(CRC* rc);                     // 00573B6A
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00573E77
    virtual void OnClick();                         // 00573A06
    virtual void Deactivate();                      // 005739F1
    virtual void Layout();                          // 005739E6

    int  m_tab;                         // +0x2C 0-3
    int  m_set;                         // +0x30 0 magic, 1 equipment, 2 items
    int  m_ids[4];                      // +0x34 the menu id of each tab
};

// The title bar that drags a menu (0x34 bytes).
class BIScroller : public BICaption
{
public:
    BIScroller();                                   // 00573E84
    ~BIScroller();                                  // 00573EB7

    virtual void Draw(CRC* rc);                     // 0057406A
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00574077
    virtual void OnClick();                         // 00573EE8
    virtual void OnDrag();                          // 00573F8A
    virtual void Deactivate();                      // 00573ED3

    int  m_dragX;                       // +0x2C mouse offset to the window
    int  m_dragY;                       // +0x30
};

// The equipment preview (0x30 bytes).
class BIEquipStatusBox : public BICaption
{
public:
    BIEquipStatusBox();                             // 00574084
    ~BIEquipStatusBox();                            // 005740AD

    virtual void Draw(CRC* rc);                     // 00574314
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00574B96
    virtual void OnClick();                         // 005740C9
    virtual void OnSlot10() {}
    virtual void OnSlot11() {}
    virtual void OnSlot12() {}
    virtual void OnMouseMove();                     // 00574194
    virtual void OnDrag();                          // 00574189
    virtual void OnSlot15() {}
    virtual void OnHover();                         // 00574254

    int  m_item;                        // +0x2C the previewed row, -1 = none
};

// One "release" button of the preview (0x38 bytes).
class BIEquipStatuBoxReleaser : public BICaption
{
public:
    BIEquipStatuBoxReleaser();                      // 00574F8F
    ~BIEquipStatuBoxReleaser();                     // 00574FEA

    virtual void Draw(CRC* rc);                     // 005750AD
    virtual void OnClick();                         // 00575006
    virtual void OnMouseMove();                     // 0057508E
    virtual void OnHover();                         // 0057506F

    int  m_slot;                        // +0x2C equipment slot 0-7
    int  m_flash;                       // +0x30 highlight counter
    BIMenu* m_menu;                     // +0x34 the item menu to refresh
};

// The help line under the menu (0x50 bytes).
class BIStatusBox : public BICaption
{
public:
    BIStatusBox();                                  // 00575494
    ~BIStatusBox();                                 // 005755DB

    virtual void Draw(CRC* rc);                     // 0057570C
    virtual void Notify(BICaption* sender, int code,
                        intptr_t a, intptr_t b, intptr_t c);       // 00575898
    virtual void OnClick();                         // 0057563E

    std::string m_line1;                // +0x2C
    std::string m_line2;                // +0x3C
    int  m_timer;                       // +0x4C frames left to show, 0 = hidden
};

extern BICaptionDeskTop g_battleDesk;   // 00E2D010

#endif
