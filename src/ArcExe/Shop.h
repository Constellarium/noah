// Shop.h - the shop list and the shop's buy screen.
//
// The shop and library lists are in shop_1.cpp, the buy screen in shop_3.cpp.
// The pages of the system screen (state 7) share the UIShopMode base.
// UIShopMode and the mode classes come from the RTTI records.

#ifndef ARC_SHOP_H
#define ARC_SHOP_H

#include <vector>
#include "UI.h"
#include "SaveList.h"

#if defined(ARC_FAMILY_2001)
#include "ShopList.h"
#else
// The items of the open shop, read from shop.txt by Load. Each entry
// is an item key and a price percentage (100 when the line has none).
class CShopList
{
public:
    CShopList();                        // 005F16CE
    ~CShopList();                       // 005F1729
    // Empty both lists. m_count is not reset here; Load does that.
    void Clear();                       // 005F1AD9
    // Read the `#shop N` block. A missing number shows "Shop Load Error".
    void Load(int number);              // 005F1777

public:
    int                      m_count;    // +0x00 number of entries
    std::vector<std::string> m_names;    // +0x04 item keys
    std::vector<int>         m_percents; // +0x14 price in percent
    int                      m_frames;   // +0x24 counted up by every shop frame
};

extern CShopList g_shopList;            // 00E459A8

// The names of one library, read from library.txt by Load (the field
// command `calllibrary N`).
class CLibraryList
{
public:
    CLibraryList();                     // 005F1B2A
    ~CLibraryList();                    // 005F1B49
    void Clear();                       // 005F1E6A
    // Read the `#library N` block. A missing number shows an error box.
    void Load(int number);              // 005F1B5F

public:
    int                      m_count;   // +0x00
    std::vector<std::string> m_names;   // +0x04 diary scrap names
};

extern CLibraryList g_libraryList;      // 00E45990

// The rows the shop box shows: the shop list filtered by one category,
// with the final prices. The object itself is defined in shop_3.cpp.
class CShopView
{
public:
    CShopView();                        // 005F1E98
    ~CShopView();                       // 005F1F06
    // Rebuild the rows for a category (0-12).
    void Filter(int category);          // 005F1F63
    void Reset();                       // 005F22CD

public:
    int                      m_count;   // +0x00 number of rows
    std::vector<std::string> m_names;   // +0x04 display names
    std::vector<int>         m_prices;  // +0x14 final prices
    std::vector<int>         m_itemIds; // +0x24 item ids
};

extern CShopView g_shopView;            // 00E459D0
#endif

// The list box of the shop and the basket (0xBC
// bytes): a UIListBox with a second number per row, kept in m_values
// and drawn right-aligned after the row's count.
class UIShopBox : public UIListBox
{
public:
    UIShopBox();                        // 005F297F
    UIShopBox(RECT rc);                 // 005F29DF
    virtual ~UIShopBox();               // 005F2A71
    virtual void Draw2d(CRC* rc);       // 005F2C3E
    virtual void Draw3d(CRC* rc);       // 005F3115

    void Add(std::string text, std::string icon, int num, int value); // 005F2AF8
    void Remove(int i);                 // 005F2B9E (not called)
    void Clear();                       // 005F2BFF

protected:
    std::vector<int> m_values;          // +0xAC
};

// The list of save records (0xBC bytes). The number of
// a row is its play time in seconds; the icon string names the party
// leader, whose portrait Draw3d puts next to the row.
class UISaveBox : public UIListBox
{
public:
    UISaveBox() {}                      // 005FB4F0 (inline)
    virtual ~UISaveBox();               // 005F322D
    virtual void Draw2d(CRC* rc);       // 005F33FA
    virtual void Draw3d(CRC* rc);       // 005F37DF

    void Add(std::string text, std::string icon, int num, int value); // 005F32B4
    void Remove(int i);                 // 005F335A (not called)
    void Clear();                       // 005F33BB

protected:
    std::vector<int> m_values;          // +0xAC
};

// The base of the panels of the mode screens (0x4C
// bytes): a UIPanel whose clicks and notifications do nothing.
class UIShopPanel : public UIPanel
{
public:
    UIShopPanel();                      // 005F3991
    virtual void Draw2d(CRC* rc);       // 005F39B0
    virtual void Draw3d(CRC* rc);       // 005F39C9
    virtual void OnLeftDown();          // 005F39EF
    virtual void OnRightDown();         // 005F39FA
    virtual void OnHover() {}           // 005980B0 (shared empty)
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F39E2
};

// The shop's item text (0x50 bytes; the constructor
// is inline): a text box with the hovered item's name, size and text.
class UIInfoPanel : public UIPanel
{
public:
    UIInfoPanel() { m_text = 0; }       // 005FB550
    virtual void Draw3d(CRC* rc);       // 005F413C
    virtual void Draw2d(CRC* rc);       // 005F4155
    virtual void OnLeftDown();          // 005F416E
    virtual void OnRightDown();         // 005F4181
    virtual void OnHover() {}           // 005980B0 (shared empty)
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F4194

    UITextBox* m_text;                  // +0x4C
};

// One basket row (0x1C bytes; constructor, copy and destructor are
// compiler-made, the default constructor folded with other empty constructors).
struct BasketEntry
{
    std::string m_name;                 // +0x00
    int         m_price;                // +0x10 unit price
    int         m_count;                // +0x14
    int         m_id;                   // +0x18 item id
};

// The basket (0x70 bytes): what the player is about to buy,
// with OK / Reset / Close buttons and the totals.
class UIBasketPanel : public UIPanel
{
public:
    UIBasketPanel();                    // 005F4489
    void Add(int id, int half);         // 005F44FC
    void Remove(int row, int n);        // 005F4631
    void Reset();                       // 005F46D4
    void Buy();                         // 005F4721
    void Recount();                     // 005F478F
    virtual void Draw3d(CRC* rc);       // 005F484B
    virtual void Draw2d(CRC* rc);       // 005F4958
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F4971
    virtual void OnLeftDown();          // 005F51BD
    virtual void OnRightDown();         // 005F5222
    virtual void OnHover() {}           // 005980B0 (shared empty)

    UIShopBox*               m_list;    // +0x4C
    int                      m_50;      // +0x50 only cleared
    int                      m_cost;    // +0x54
    int                      m_weight;  // +0x58
    int                      m_free;    // +0x5C capacity - carried
    std::vector<BasketEntry> m_entries; // +0x60
};

// The money and weight line (0x58 bytes; constructor
// is inline).
class UIMoneyPanel : public UIPanel
{
public:
    UIMoneyPanel() {}                   // 005FB5D0
    void Fetch();                       // 005F53EE
    virtual void Draw2d(CRC* rc) {}     // 00609190 (shared empty)
    virtual void Draw3d(CRC* rc);       // 005F5433
    virtual void OnLeftDown() {}        // 005980B0 (shared empty)
    virtual void OnRightDown() {}       // 005980B0 (shared empty)
    virtual void OnHover() {}           // 005980B0 (shared empty)
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b) {} // 005FB5F0

    int m_money;                        // +0x4C
    int m_carried;                      // +0x50
    int m_capacity;                     // +0x54
};

class UIBuyMode;

// The shop's item list (0x60 bytes): six category radio
// buttons over a list box of the filtered items.
class UIBuyShopPanel : public UIShopPanel
{
public:
    UIBuyShopPanel();                   // 005F3A05
    virtual void Draw2d(CRC* rc);       // 005F3A42
    virtual void Draw3d(CRC* rc);       // 005F3A5B
    virtual void OnLeftDown();          // 005F3FC0
    virtual void OnRightDown();         // 005F3FEF
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F3A74

    int         m_category;             // +0x4C radio button picked (0-5)
    UIBuyMode*  m_mode;                 // +0x50 set by UIBuyMode
    int         m_54;                   // +0x54 not used
    UIListBox*  m_list;                 // +0x58
    int         m_set;                  // +0x5C 0 equipment, 1 goods
};

// The party and stat comparison panel of the buy screen (0x17C bytes):
// one animated portrait per party member, each
// with its six stats now and, for the item picked in the shop list,
// after equipping it. A member who may equip the item is highlighted.
class UIStatusPanel : public UIPanel
{
public:
    UIStatusPanel();                    // 005F554D
    // work the stats out again for the picked item.
    void Fill();
    // zero the stats and take the highlight off every portrait.
    void Clear();
    virtual void Draw3d(CRC* rc);       // 005F59F8
    virtual void OnLeftDown();          // 005F5BE0 (empty)
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F5BEB

    // +0x4C never used. Only the element size is known: 4 bytes, with a
    // trivial destructor. The real type is unknown, and it is not int:
    // shop_3 has its own list iterator comparison, which an int list
    // would have shared. This named enum is a 4-byte stand-in.
    enum ESUnkName { ESUnkName_unknown };
    std::list<ESUnkName> m_names;
    UIListBox*  m_list;                 // +0x58 the shop list, for the picked item
    int         m_now[6][6];            // +0x5C [party slot][stat]
    int         m_after[6][6];          // +0xEC the same with the item on
};

// A points panel built on the status panel (0x23C bytes): HP, LSP, ESP
// and PSP as "now / max" for each member. Nothing makes one, so it has
// no constructor or vtable in the game; only these four functions are
// left, probably from a removed screen.
class UIPointsPanel : public UIStatusPanel
{
public:
    // copy each member's points, max first, into m_points.
    void FillPoints();
    // zero m_points.
    void ClearPoints();
    virtual void Draw3d(CRC* rc);       // 005F5E9F
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F5FD3

    int         m_points[6][8];         // +0x17C max HP, HP, max LSP, LSP, ...
};

// The base of the item panels of the inn and the party screen
// (0x50 bytes; the constructor is inline).
// Every slot only goes on to UIPanel.
class UIItemPanel : public UIPanel
{
public:
    UIItemPanel() { m_list = 0; }       // 005FB6F0
    virtual void Draw3d(CRC* rc);       // 005F601A
    virtual void Draw2d(CRC* rc);       // 005F6033
    virtual void OnLeftDown();          // 005F604C
    virtual void OnRightDown();         // 005F605F
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F6072 (empty)

    UIListBox*  m_list;                 // +0x4C
};

// The inn storage list (its constructor is
// empty). A right click on a row opens the take-out menu, choosing one
// of its rows takes that many out (code 0x12).
class UIInnItemPanel : public UIItemPanel
{
public:
    UIInnItemPanel() {}                 // 005FB6D0
    virtual void OnRightDown();         // 005F765C
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F728F

    int         m_category;             // +0x50 item category shown
};

// The carried items at the inn (its constructor
// is empty), with the tabs items / equipment / all, money and
// weight. A right click opens the store menu; choosing a row stores
// that many (code 0x12). Books (type 0xE) cannot be stored.
class UIPartyItemPanel : public UIItemPanel
{
public:
    UIPartyItemPanel() {}               // 005FB770
    virtual void Draw3d(CRC* rc);       // 005F7F06
    virtual void OnRightDown();         // 005F8063
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F77D8
    void Fetch();                       // 005F801E

    int         m_category;             // +0x50 item category shown
    int         m_money;                // +0x54
    int         m_carried;              // +0x58
    int         m_capacity;             // +0x5C
};

// A lone Draw2d that no vtable holds: a bitmap named by a
// string at +0x4C drawn 15 pixels up and left of the panel, then the
// UIPanel pass. Probably what is left of a removed panel.
class UIBitmapPanel : public UIPanel
{
public:
    virtual void Draw2d(CRC* rc);       // 005F81FB (unreferenced)

    std::string m_bitmap;               // +0x4C
};

// The right-hand panel of the save screen (its
// constructor is empty): the thumbnail, money and party of
// the record under the mouse (code 0x11 copies it in; -1 clears it).
class UISaveInfoPanel : public UIPanel
{
public:
    UISaveInfoPanel() {}                // 005FB790
    virtual void Draw2d(CRC* rc);       // 005F8242
    virtual void Draw3d(CRC* rc);       // 005F839F
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F84E8

    CSaveRecord m_record;               // +0x4C m_playTime -1 = none
};

// The same on the load screen;
// only the first button differs.
class UILoadInfoPanel : public UISaveInfoPanel
{
public:
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F8702
};

// The list of saves on the save screen.
class UISaveListPanel : public UIPanel
{
public:
    UISaveListPanel() { m_list = 0; }   // 005FB800
    virtual void Draw2d(CRC* rc);       // 005F891C
    virtual void OnRightDown();         // 005F8935
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F89FD

    int         m_4C;                   // +0x4C set to 0 by code 0xC, not read
    CNameTable  m_names;                // +0x50 Name.txt
    UISaveBox*  m_list;                 // +0x60
    CSaveList   m_saves;                // +0x64
};

// The list of saves on the load screen: rows are the saves only, and the other codes go to the save
// list's handler.
class UILoadListPanel : public UISaveListPanel
{
public:
    UILoadListPanel() {}                // 005FB900
    virtual void OnRightDown();         // 005F921E
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F92D3
};

// One character card of the party screens and the tactics page, 0x54
// bytes. Its constructor and destructor are made by
// the compiler (the two strings). What m_values holds depends on the
// page: points as max/now pairs, or ATK, DEF, SPD and CRI.
struct CCharCard
{
    // draw the card centred on (m_x, m_y): a red frame when
    // `highlighted`, the walking sprite, "Lv" (not in mode 5), then by
    // `mode`: 0 the English name in capitals, 1 the four points, 2 the
    // four stats, 3 and 4 the names of the first and last four pieces
    // of equipment.
    void Draw(CRC* rc, int mode, int highlighted);

    int         m_char;                 // +0x00 character id
    int         m_x;                    // +0x04 centre
    int         m_y;                    // +0x08
    std::string m_spr;                  // +0x0C sprite file
    std::string m_act;                  // +0x1C action file
    // +0x2C one array of ten: the implicit copy constructor
    // copies it with one rep movs of ten dwords and the implicit
    // operator= with one loop of ten. [8] (+0x4C) is the
    // level (the tactic in the tactics pane), [9] (+0x50) the experience.
    int         m_values[10];
};

// The base of the party panels (0x64 bytes; the
// constructor is inline and leaves +0x5C/+0x60 unset). It holds one card per
// character; a right click turns to the next of five pages.
class UIPartyPanel : public UIPanel
{
public:
    UIPartyPanel() {}                   // 005FBA30
    virtual void Draw3d(CRC* rc);       // 005F607F
    virtual void Draw2d(CRC* rc);       // 005F6098
    virtual void OnLeftDown();          // 005F60B1
    virtual void OnRightDown();         // 005F60C4
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F6119 (empty)

    std::vector<CCharCard> m_cards;     // +0x4C
    int         m_hover;                // +0x5C card under the mouse, -1 none
    int         m_page;                 // +0x60 0 to 4
};

// The bench of the inn's party screen (constructor
// inline): one card per benched character; picking one puts
// it back into the party.
class UIInnPartyPanel : public UIPartyPanel
{
public:
    UIInnPartyPanel() {}                // 005FBA10
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F6689
    // one card per benched character, five to a row.
    void Fill();
    // the card under the mouse, or -1.
    int  HitCard();
    virtual void Draw3d(CRC* rc);       // 005F6C5D
    // a click picks a card (code 0xE); a second click on the
    // same card sends 0x12, which puts the character back in the party.
    virtual void OnLeftDown();
};

// The party of the inn's party screen (constructor
// inline): one card per member in a row of six; picking one
// twice benches the character, unless they are the last member.
class UICurPartyPanel : public UIPartyPanel
{
public:
    UICurPartyPanel() {}                // 005FBB60
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F6D47
    // one card per party member.
    void Fill();
    virtual void Draw3d(CRC* rc);       // 005F70E6
    // the card under the mouse, or -1.
    int  HitCard();
    virtual void OnLeftDown();          // 005F721B
};

// The base of the mode screens: every mouse slot, the draw passes and Notify go to all
// children. The destructors of the modes are compiler-made.
class UIShopMode : public UIObject
{
public:
    UIShopMode();                       // 005FAD02
    virtual void Draw2d(CRC* rc);       // 005FAD21
    virtual void Draw3d(CRC* rc);       // 005FAD8C
    virtual void OnHover();             // 005FADF7
    virtual void OnLeftDown();          // 005FAE5C
    virtual void OnLeftUp();            // 005FAEC1
    virtual void OnRightDown();         // 005FAF26
    virtual void OnRightUp();           // 005FAF8B
    virtual void OnWheel();             // 005FAFF0
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005FB055

    UIStatusPanel*  m_status;           // +0x14 buy screen only
};

// The buy screen (0x28 bytes). Notification 0xC with
// the shop kind builds its five panels.
class UIBuyMode : public UIShopMode
{
public:
    UIBuyMode();                        // 005F9976
    virtual void Draw2d(CRC* rc);       // 005F9E01
    virtual void Draw3d(CRC* rc);       // 005F9E1A
    virtual void OnHover();             // 005F9E33
    virtual void OnLeftDown();          // 005F9E46
    virtual void OnLeftUp();            // 005F9E59
    virtual void OnRightDown();         // 005F9E6C
    virtual void OnRightUp();           // 005F9E7F
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005F9E92

    UIBuyShopPanel* m_shop;             // +0x18
    UIBasketPanel*  m_basket;           // +0x1C
    UIMoneyPanel*   m_money;            // +0x20
    UIInfoPanel*    m_info;             // +0x24
};

// The four pages of the system screen (game state 7), chosen by
// CArcturusFrame::m_callMode. Slot 2 adds the page header
// <name>-l.tga / <name>-r.tga.
class UIItemBoxMode : public UIShopMode     // vtable 00641DE8, 0x24 bytes
{
public:
    UIItemBoxMode();                    // 005F9EB7
    virtual void Draw2d(CRC* rc);       // 005FA16C
    virtual void Draw3d(CRC* rc);       // 005FA185
    virtual void OnHover();             // 005FA244
    virtual void OnLeftDown();          // 005FA257
    virtual void OnLeftUp();            // 005FA26A
    virtual void OnRightDown();         // 005FA27D
    virtual void OnRightUp();           // 005FA290
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005FA2F5

    UIInfoPanel*      m_info;           // +0x18
    UIInnItemPanel*   m_storage;        // +0x1C
    UIPartyItemPanel* m_items;          // +0x20
};

class UISaveMode : public UIShopMode        // vtable 00641E98, 0x20 bytes
{
public:
    UISaveMode();                       // 005FA31A
    virtual void Draw2d(CRC* rc);       // 005FA50C
    virtual void Draw3d(CRC* rc);       // 005FA525
    virtual void OnHover();             // 005FA5E4
    virtual void OnLeftDown();          // 005FA5F7
    virtual void OnLeftUp();            // 005FA60A
    virtual void OnRightDown();         // 005FA61D
    virtual void OnRightUp();           // 005FA630
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005FA643

    UISaveInfoPanel* m_info;            // +0x18
    UISaveListPanel* m_list;            // +0x1C
};

class UILoadMode : public UIShopMode        // vtable 00641F1C, 0x20 bytes
{
public:
    UILoadMode();                       // 005FA668
    virtual void Draw2d(CRC* rc);       // 005FA85A
    virtual void Draw3d(CRC* rc);       // 005FA873
    virtual void OnHover();             // 005FA932
    virtual void OnLeftDown();          // 005FA945
    virtual void OnLeftUp();            // 005FA958
    virtual void OnRightDown();         // 005FA96B
    virtual void OnRightUp();           // 005FA97E
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005FA991

    UILoadInfoPanel* m_info;            // +0x18
    UILoadListPanel* m_list;            // +0x1C
};

class UIPartyMode : public UIShopMode       // vtable 00641FA0, 0x20 bytes
{
public:
    UIPartyMode();                      // 005FA9B6
    virtual void Draw2d(CRC* rc);       // 005FABA6
    virtual void Draw3d(CRC* rc);       // 005FABBF
    virtual void OnHover();             // 005FAC7E
    virtual void OnLeftDown();          // 005FAC91
    virtual void OnLeftUp();            // 005FACA4
    virtual void OnRightDown();         // 005FACB7
    virtual void OnRightUp();           // 005FACCA
    virtual void Notify(UIObject* sender, int code, intptr_t a, intptr_t b); // 005FACDD

    UIInnPartyPanel* m_bench;           // +0x18
    UICurPartyPanel* m_party;           // +0x1C
};

#endif // ARC_SHOP_H
