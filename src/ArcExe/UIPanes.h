// UIPanes.h - the pages of the in-game menu and the three tabs that
// hold them (UIStatusTab, UIDiaryTab, UITacticsTab).
//
// The tabs and the option page are in ui_pane_world.cpp; the other
// pages are in the page files before it.

#ifndef ARC_UIPANES_H
#define ARC_UIPANES_H

#include "Common.h"
#include "UI.h"
#include "UIWidgets.h"
#include "Shop.h"

// ---------------------------------------------------------------------
// ui_pane.cpp.

// The spell list of the magic page (0xF0 bytes): a
// UIListBox with four numbers per row. m_a, m_b and m_c are drawn
// right-aligned after the row's number with the matching icon of
// system\magic.spr; a row whose m_usable is 0 is drawn grey and cannot
// be selected.
class UIMagicBox : public UIListBox
{
public:
    UIMagicBox();                               // 005892E0
    UIMagicBox(RECT rc);                        // 00589382
    virtual ~UIMagicBox();                      // 00589456
    virtual void Draw2d(CRC* rc);               // 005898C0
    virtual void Draw3d(CRC* rc);               // 00589F79
    virtual void OnLeftDown();                  // 00589814
    virtual void OnRightDown();                 // 0058986A
    virtual void OnWheel();                     // 0058A2D2

    void Add(std::string text, int usable, int num, int a, int b, int c); // 00589597
    void Remove(int i);                         // 0058966C
    void Clear();                               // 00589751

protected:
    std::vector<int> m_a;                       // +0xAC
    std::vector<int> m_b;                       // +0xBC
    std::vector<int> m_c;                       // +0xCC
    std::vector<int> m_usable;                  // +0xDC
    int              m_tick;                    // +0xEC icon animation
};

// The skill list of the skill page (0xDC bytes): as
// UIMagicBox with two numbers and the I.S.P. / E.S.P. / P.S.P. tags.
class UISkillBox : public UIListBox
{
public:
    UISkillBox();                               // 0058A2EE
    UISkillBox(RECT rc);                        // 0058A37A
    virtual ~UISkillBox();                      // 0058A438
    virtual void Draw2d(CRC* rc);               // 0058A7FA
    virtual void Draw3d(CRC* rc);               // 0058ADD2
    virtual void OnLeftDown();                  // 0058A74E
    virtual void OnRightDown();                 // 0058A7A4
    virtual void OnWheel();                     // 0058B017

    void Add(std::string text, int usable, int num, int a, int b); // 0058A53B
    void Remove(int i);                         // 0058A5FE
    void Clear();                               // 0058A6B7

protected:
    std::vector<int> m_a;                       // +0xAC
    std::vector<int> m_b;                       // +0xBC
    std::vector<int> m_usable;                  // +0xCC
};

// The help line at the bottom of the menu (0x34 bytes):
// two text lines set by every hover handler, the money and the carried
// weight.
class UIStatusBar : public UIObject
{
public:
    UIStatusBar();                              // 00596D49
    virtual ~UIStatusBar() {}                   // inline COMDAT 005984D0
    virtual void Draw2d(CRC* rc);               // 00596E5C
    virtual void Draw3d(CRC* rc);               // 00596EE3
    void Set(std::string line1, std::string line2); // 00596DC5
    void Reset();                               // 00596E31

protected:
    std::string m_line1;                        // +0x14
    std::string m_line2;                        // +0x24
};

extern UIStatusBar* g_statusBar;                // 00E2D164

// The base of every page (0x14 bytes).
// A two-column table of labelled numbers (0x78 bytes),
// used by the item diary for the stats.
class UIListBox3d : public UIObject
{
public:
    UIListBox3d();                              // 00596FC7
    UIListBox3d(RECT rc);                       // 005970EE
    virtual ~UIListBox3d();                     // 00597037, slot 0 via 00598540
    virtual void Draw3d(CRC* rc);               // 0059735C
    virtual void OnLeftDown();                  // 005974C9 (empty)
    virtual void OnHover();                     // 005974D4 (empty)
    virtual void OnWheel();                     // 005974DF (empty)
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00597347 (empty)

    // The area, the number of columns and whether the
    // numbers are drawn.
    void Setup(RECT rc, int cols, int showValues);
    // Append a row; the label is a message key (Translate).
    void Add(std::string label, int value);
    void Clear();                               // 005972EC

    int Width() { return m_innerRight - m_innerLeft; }
    int Height() { return m_innerBottom - m_innerTop; }

protected:
    int  m_left;                                // +0x14
    int  m_right;                               // +0x18
    int  m_top;                                 // +0x1C
    int  m_bottom;                              // +0x20
    int  m_padX;                                // +0x24 7
    int  m_padY;                                // +0x28 7
    int  m_cols;                                // +0x2C
    int  m_30;                                  // +0x30 not used
    int  m_34;                                  // +0x34 not used
    int  m_showValues;                          // +0x38
    int  m_3C;                                  // +0x3C not used
    int  m_innerLeft;                           // +0x40
    int  m_innerTop;                            // +0x44
    int  m_innerRight;                          // +0x48
    int  m_innerBottom;                         // +0x4C
    int  m_cols2;                               // +0x50 the column count used by Draw3d
    int  m_count;                               // +0x54
    std::vector<std::string> m_labels;          // +0x58
    std::vector<int> m_values;                  // +0x68
};

class UIPane : public UIObject
{
public:
    UIPane() {}                                 // inline COMDAT 00597F30
    // Empty overrides of the UIObject slots 5 and 6 (merged with the other
    // empty functions). Declared after the constructor so the
    // constructor is emitted first and the names of the UIPane vtable do
    // not end up in an empty function's COMDAT checksum.
    virtual void OnLeftUp() {}                  // slot 5
    virtual void OnRightUp() {}                 // slot 6
    virtual ~UIPane() {}                        // inline COMDAT 00597F80, slot 0 via 00597F50
    virtual void OnLeftDown();                  // 0060694C
    virtual void OnHover();                     // 00606957
    // Slot 10: the tab calls it after it switched to the page and after
    // a change of the shown character.
    virtual void Refresh();                     // 00606941
};

// The pages built by the tabs (code in the earlier page files). Only the
// constructor is called from ui_pane_world.cpp; the size is the one passed to new.
// The item page (0x20 bytes).
class UIItemPane : public UIPane
{
public:
    UIItemPane();                               // 0058B033
    virtual void Draw2d(CRC* rc);               // 0058B086
    virtual void Draw3d(CRC* rc);               // 0058B1F2
    virtual void OnLeftDown();                  // 0058B87A
    virtual void OnRightDown();                 // 0058BBB7
    virtual void OnHover();                     // 0058BE87
    virtual void OnWheel();                     // 0058C038
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0058C054
    virtual void Refresh();                     // 0058B066

protected:
    int        m_category;                      // +0x14 g_items category, 5 at first
    UIListBox* m_list;                          // +0x18 the item list
    int        m_1C;                            // +0x1C -1 (not traced)
};

// The equipment page (0x20 bytes).
class UIEquipPane : public UIPane
{
public:
    UIEquipPane();                              // 0058D0AE
    virtual void Draw2d(CRC* rc);               // 0058D0F7
    virtual void Draw3d(CRC* rc);               // 0058D57F
    virtual void OnLeftDown();                  // 0058E522
    virtual void OnRightDown();                 // 0058E9C2
    virtual void OnLeftUp();                    // 0058E7AC
    virtual void OnHover();                     // 0058E811
    virtual void OnWheel();                     // 0058DC39
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0058DC55
    virtual void Refresh();                     // 0058D0D7
    // The equipment slot under the mouse (0-3 left column,
    // 4-7 right column), or -1.
    int HitSlot();

protected:
    int        m_category;                      // +0x14 g_items category, 10 at first
    UIListBox* m_list;                          // +0x18 the item list
    int        m_slot;                          // +0x1C the picked equipment slot
};

class UIStatusPane : public UIPane              // 0x18 bytes
{
public:
    UIStatusPane();                             // 0058EECB
    virtual void Draw2d(CRC* rc);               // 0058EEF5
    virtual void Draw3d(CRC* rc);               // 0058FA99
    virtual void OnLeftDown();                  // 00590D91 (empty)
    virtual void OnHover();                     // 00590D9C
    virtual void Refresh();                     // 0058EEEA (empty)
protected:
    BYTE m_pad14[0x18 - 0x14];
};

class UIMagicPane : public UIPane               // 0x1C bytes
{
public:
    UIMagicPane();                              // 0059124D
    virtual void Draw2d(CRC* rc);               // 00591296
    virtual void Draw3d(CRC* rc);               // 00591402
    virtual void OnLeftDown();                  // 00591A8A
    virtual void OnRightDown();                 // 00591C0B
    virtual void OnHover();                     // 00591D01
    virtual void OnWheel();                     // 00591E3D
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00591EA2
    virtual void Refresh();                     // 00591276

protected:
    int         m_category;                     // +0x14 g_spells element, 4 (all) after build
    UIMagicBox* m_list;                         // +0x18 the spell list
};

class UISkillPane : public UIPane               // 0x1C bytes
{
public:
    UISkillPane();                              // 00592768
    virtual void Draw2d(CRC* rc);               // 005927B1
    virtual void Draw3d(CRC* rc);               // 0059291D
    virtual void OnLeftDown();                  // 00592FA5
    virtual void OnRightDown();                 // 00593126
    virtual void OnHover();                     // 0059321C
    virtual void OnWheel();                     // 00593358
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005933BD
    virtual void Refresh();                     // 00592791

protected:
    int         m_category;                     // +0x14 g_skillList pool, 3 (all) after build
    UISkillBox* m_list;                         // +0x18 the skill list
};

class UIItemDiaryPane : public UIPane           // 0x30 bytes
{
public:
    UIItemDiaryPane();                          // 00593B3D
    virtual void Draw2d(CRC* rc);               // 00593B8B
    virtual void Draw3d(CRC* rc);               // 00593C1F
    virtual void OnLeftDown();                  // 00593C8A
    virtual void OnLeftUp();                    // 00593DB9
    virtual void OnHover();                     // 00593CEF
    virtual void OnWheel();                     // 00593D54
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00593E1E
    virtual void Refresh();                     // 00593B66

protected:
    int          m_14;                          // +0x14 not used
    UIListBox*   m_list;                        // +0x18 the entries
    UITextBox*   m_text;                        // +0x1C the diary text
    UIListBox3d* m_stats;                       // +0x20 STR ... CRI
    UIBitmap*    m_pic;                         // +0x24 the item sprite
    UITitle*     m_title;                       // +0x28 names and description
    int          m_category;                    // +0x2C the chosen tab
};

class UIMonsterPane : public UIPane             // 0x2C bytes
{
public:
    UIMonsterPane();                            // 00594BA5
    virtual void Draw2d(CRC* rc);               // 00594BF3
    virtual void Draw3d(CRC* rc);               // 00594C87
    virtual void OnLeftDown();                  // 00594CF2
    virtual void OnLeftUp();                    // 00594E21
    virtual void OnHover();                     // 00594D57
    virtual void OnWheel();                     // 00594DBC
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00594E86
    virtual void Refresh();                     // 00594BCE

protected:
    int        m_14;                            // +0x14 not used
    UIListBox* m_list;                          // +0x18 the entries
    UITextBox* m_text;                          // +0x1C the diary text
    UIBitmap*  m_pic;                           // +0x20 the monster picture
    UITitle*   m_title;                         // +0x24 names and description
    int        m_category;                      // +0x28 the chosen tab
};

class UIScrapPane : public UIPane               // 0x28 bytes
{
public:
    UIScrapPane();                              // 00595780
    virtual void Draw2d(CRC* rc);               // 005957CE
    virtual void Draw3d(CRC* rc);               // 00595862
    virtual void OnLeftDown();                  // 005958CD
    virtual void OnLeftUp();                    // 005959FC
    virtual void OnHover();                     // 00595932
    virtual void OnWheel();                     // 00595997
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 00595A61
    virtual void Refresh();                     // 005957A9

protected:
    int        m_14;                            // +0x14 not used
    UIListBox* m_list;                          // +0x18 the entries
    UITextBox* m_text;                          // +0x1C the diary text
    UITitle*   m_title;                         // +0x20 made but never filled
    int        m_category;                      // +0x24 the chosen tab
};

class UITacticsPane : public UIPane             // 0x40 bytes
{
public:
    UITacticsPane();                            // 00596235
    // No declared destructor: the implicit one does not store the vtable again.
    virtual void Draw2d(CRC* rc);               // 0059629D
    virtual void Draw3d(CRC* rc);               // 0059635B
    virtual void OnLeftDown();                  // 005963FF
    virtual void OnRightDown();                 // 005964BB
    virtual void OnHover();                     // 005965DA
    virtual void OnWheel();                     // 00596575
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0059663F
    virtual void Refresh();                     // 00596292
    void MakeCards();                           // 00596AE0

protected:
    int                    m_14;                // +0x14 not used
    std::vector<CCharCard> m_cards;             // +0x18
    UIListBox*             m_boxes[6];          // +0x28 one tactics list per member
};

// ---------------------------------------------------------------------
// ui_pane_world.cpp.

// The skin bitmaps found by the option page: "skin\name.bmp", one per
// file in bmp/skin. Also read by UIItemMode.
extern std::vector<std::string> g_skinNames;    // 00E2D1BC
// Custom skin `index` (0 = skin 24), or null if it is not in the folder.
const std::string* GetSkinName(int index);

// Tab 0 of the menu (0x64 bytes): the party column on
// the left and the Status / Item / Equip / Magic / Skill pages.
class UIStatusTab : public UITab
{
public:
    UIStatusTab();                              // 00599C70
    virtual ~UIStatusTab();                     // 00599E13, slot 0 via 0059D290
    virtual void Select(int n);                 // 0059A082
    void Rebuild();                             // 0059A20F
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0059A42B
    virtual void Draw2d(CRC* rc);               // 0059A847
    virtual void Draw3d(CRC* rc);               // 0059A88F
    virtual void OnLeftDown();                  // 0059A992
    virtual void OnRightDown();                 // 0059AC01
    virtual void OnHover();                     // 0059ADBD
    virtual void OnWheel();                     // 0059AF92

protected:
    std::vector<UICheckIcon*> m_members;        // +0x34 one icon per party slot
    UICheckIcon*  m_curMember;                  // +0x44
    int           m_curIndex;                   // +0x48 party slot shown
    UICheckIcon*  m_hoverMember;                // +0x4C
    UIPane*       m_item;                       // +0x50
    UIPane*       m_equip;                      // +0x54
    UIPane*       m_status;                     // +0x58
    UIPane*       m_magic;                      // +0x5C
    UIPane*       m_skill;                      // +0x60
};

// Tab 1 (0x5C bytes): the three encyclopaedias and the
// Records / Options / Exit icons.
class UIDiaryTab : public UITab
{
public:
    UIDiaryTab();                               // 0059AFAE
    virtual ~UIDiaryTab();                      // 0059B116, slot 0 via 0059D510
    virtual void Select(int n);                 // 0059B34E
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0059B3DE
    virtual void Draw2d(CRC* rc);               // 0059B698
    virtual void Draw3d(CRC* rc);               // 0059B6EC
    virtual void OnLeftDown();                  // 0059B7A1
    virtual void OnRightDown();                 // 0059BA47
    virtual void OnHover();                     // 0059BA52
    virtual void OnWheel();                     // 0059BB32

protected:
    std::vector<UICheckIcon*> m_icons;          // +0x34 Records, Options, Exit
    UICheckIcon*  m_curIcon;                    // +0x44
    UICheckIcon*  m_hoverIcon;                  // +0x48
    UIPane*       m_itemDiary;                  // +0x4C
    UIPane*       m_monster;                    // +0x50
    UIPane*       m_scrap;                      // +0x54
    UIPane*       m_option;                     // +0x58
};

// Tab 2 (0x74 bytes): one page, the tactics cards.
class UITacticsTab : public UITab
{
public:
    UITacticsTab();                             // 0059BB4E
    virtual ~UITacticsTab() {}                  // inline COMDAT 0059D570, slot 0 via 0059D540
    virtual void Select(int n);                 // 0059BBB3
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0059BBCC
    virtual void Draw2d(CRC* rc);               // 0059BC75
    virtual void Draw3d(CRC* rc);               // 0059BCBD
    virtual void OnLeftDown();                  // 0059BCDF
    virtual void OnRightDown();                 // 0059BCFB
    virtual void OnHover();                     // 0059BD17
    virtual void OnWheel();                     // 0059BD33

protected:
    UITacticsPane m_pane;                       // +0x34
};

// The option page of the diary tab (0x208 bytes).
class UIOptionPane : public UIPane
{
public:
    UIOptionPane();                             // 0059BD4F
    virtual ~UIOptionPane() {}                  // inline COMDAT 0059D600, slot 0 via 0059D5D0
    virtual void Refresh();                     // 0059C1E0
    virtual void Draw2d(CRC* rc);               // 0059C200
    virtual void Draw3d(CRC* rc);               // 0059CAAD
    virtual void OnLeftDown();                  // 0059CB18
    virtual void OnRightDown();                 // 0059CB7D
    virtual void OnHover();                     // 0059CBFC
    virtual void OnWheel();                     // 0059CC61
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 0059CCC6
    void layoutOptionWidgets();

protected:
    int          m_unused14;                    // +0x14 set to 0, never read
#if defined(ARC_FAMILY_2001)
    // The 2001 family option page is 0x30 bytes and starts with a
    // CD-music volume bar. The texts are locals of Draw2d and Notify;
    // the pane keeps none.
    UIScrollBar* m_cdVolume;                    // +0x18
    UIScrollBar* m_volume;                      // +0x1C
    UIGroupBox*  m_frameGroup;                  // +0x20
    UISpin*      m_font;                        // +0x24
    UISpin*      m_skin;                        // +0x28
    UISpin*      m_keys;                        // +0x2C
#else
    UIScrollBar* m_sfxVolume = nullptr;
    UIScrollBar* m_volume;                      // +0x18
    UIGroupBox*  m_sfxGroup = nullptr;
    UIGroupBox*  m_musicGroup = nullptr;
    UIGroupBox*  m_frameGroup;                  // +0x1C
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
    // China and RotP have a font spin in front of the skin and key spins.
    UISpin*      m_font;                        // +0x20
    UISpin*      m_skin;                        // +0x24
    UISpin*      m_keys;                        // +0x28
    // All seven labels are written; Draw2d skips only 3 and 4.
    char         m_labels[7][20];               // +0x2C
    char         m_keyNames[4][20];             // +0xB8 rotate, zoom, act, jump
    char         m_hotkeys[8][20];              // +0x108 name and key, in pairs
    char         m_frames[5][20];               // +0x1A8 the frame radios
#else
    UISpin*      m_skin;                        // +0x20
    UISpin*      m_keys;                        // +0x24
    // The texts, filled once by the constructor (translated where they
    // are Korean). Label 2 is never written and labels 3 and 4 are
    // never drawn.
    char         m_labels[7][20];               // +0x28
    char         m_keyNames[4][20];             // +0xB4 rotate, zoom, act, jump
    char         m_hotkeys[8][20];              // +0x104 name and key, in pairs
    char         m_frames[5][20];               // +0x1A4 the frame radios
#endif
#endif // ARC_FAMILY_2001
};

#endif // ARC_UIPANES_H
