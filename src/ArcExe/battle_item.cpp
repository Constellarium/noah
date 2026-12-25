// battle_item.cpp
//
// CBattleItem is an item that a fighter uses in battle. The item command
// creates it. It flies from the user to the target, either
// straight (weapons such as darts and boomerangs) or in an arc (food,
// potions, stones), and applies the item (CSession::UseItem) when it
// arrives. How it flies comes from one row of the table g_itemFlight.
//

#include "Common.h"
#include "BattleItem.h"
#include "Session.h"
#include "Item.h"
#include "Wave.h"

// The item-flight table. Every row's name is the item key it was meant
// for, but nothing reads the names (see Init). The comments give the
// row number and the item.
ItemFlight g_itemFlight[102] = {
    { "\xb5\xb9\xb8\xe6\xc0\xcc",              0,  64, 1, 43.0f },   //   0 stone
    { "\xbe\xc6\xc5\xa9\xb8\xae\xbd\xba",      0,  65, 0, 2.5f },   //   1 Acris
    { "\xc3\xe0\xc1\xa6\xbf\xeb_\xc6\xf8\xc1\xd7", 0,  66, 1, 43.0f },   //   2 festival firecracker (the table has an underscore)
    { "\xba\xce\xb8\xde\xb6\xfb",              0,  67, 0, 2.5f },   //   3 boomerang
    { "\xb4\xd9\xc6\xae",                      0,  68, 0, 2.5f },   //   4 dart
    { "\xbf\xec\xc4\xa1\xb3\xd7",              0,  69, 0, 2.5f },   //   5 uchine
    { "\xc7\xc1\xb6\xf5\xbd\xc3\xbd\xba\xc4\xab", 0,  70, 0, 2.5f },   //   6 francisca
    { "\xc3\xad\xc5\xa9\xb6\xf7",              0,  71, 0, 2.5f },   //   7 chakram
    { "\xbc\xf6\xb8\xae\xb0\xcb",              0,  72, 0, 2.5f },   //   8 shuriken
    { "\xc7\xe6\xb9\xee",                      0,  73, 0, 2.5f },   //   9 heolbaet
    { "\xc5\xb0\xb6\xf3\xbc\xf6",              0,  74, 0, 2.5f },   //  10 kirasu
    { "\xb8\xf9\xbf\xd5\xb0\xa1",              0,  75, 0, 2.5f },   //  11 mongwangga
    { "\xbf\xef\xb6\xf3\xbd\xba",              0,  76, 0, 2.5f },   //  12 ulas
    { "\xc3\xb6\xb1\xb8",                      0,  77, 1, 43.0f },   //  13 iron ball
    { "\xbc\xba\xbc\xf6",                      0,  78, 1, 43.0f },   //  14 holy water
    { "\xb8\xf1\xc5\xb9",                      0,  79, 1, 43.0f },   //  15 moktak (wooden bell)
    { "\xc8\xad\xbf\xb0\xba\xb4",              0,  80, 1, 43.0f },   //  16 fire bottle
    { "\xc3\xd6\xb7\xe7\xc5\xba",              0,  81, 1, 43.0f },   //  17 tear-gas grenade
    { "\xb5\xb6\xb9\xf6\xbc\xb8",              0,  82, 0, 2.5f },   //  18 poison mushroom
    { "\xb8\xf9\xb1\xe2\xc0\xaf",              0,  83, 1, 43.0f },   //  19 monggiyu
    { "\xbd\xca\xc0\xda\xbc\xae",              0,  84, 0, 2.5f },   //  20 cross stone
    { "\xb9\xc4\xb6\xf3\xbd\xba",              0,   0, 0, 2.5f },   //  21 mulas
    { "\xc8\xc6\xc1\xa6\xbf\xac\xbe\xee",      0,   1, 1, 43.0f },   //  22 smoked salmon
    { "\xbc\xf6\xb9\xda",                      0,   2, 1, 43.0f },   //  23 watermelon
    { "\xb0\xa8",                              0,   3, 1, 43.0f },   //  24 persimmon
    { "\xb7\xb9\xb8\xf3",                      0,   4, 1, 43.0f },   //  25 lemon
    { "\xb7\xb9\xb8\xf0\xb3\xd7\xc0\xcc\xb5\xe5", 0,   5, 1, 43.0f },   //  26 lemonade
    { "\xb8\xe1\xb7\xd0",                      0,   6, 1, 43.0f },   //  27 melon
    { "\xb9\xd9\xb3\xaa\xb3\xaa",              0,   7, 1, 43.0f },   //  28 banana
    { "\xbb\xe7\xb0\xfa",                      0,   8, 1, 43.0f },   //  29 apple
    { "\xbb\xa7",                              0,   9, 1, 43.0f },   //  30 bread
    { "\xbd\xb4\xba\xf1\xc4\xab\xc0\xc7\xbf\xad\xb8\xc5", 0,  10, 1, 43.0f },   //  31 Shubika's fruit
    { "\xc3\xbc\xb8\xae",                      0,  11, 1, 43.0f },   //  32 cherry
    { "\xb9\xe8",                              0,  12, 1, 43.0f },   //  33 pear
    { "\xb1\xd7\xb7\xb9\xc0\xcc\xc7\xc1\xc8\xc4\xb8\xa3\xc3\xf7", 0,  13, 1, 43.0f },   //  34 grapefruit
    { "\xbe\xe7\xb4\xd9\xb7\xa1",              0,  14, 1, 43.0f },   //  35 kiwi
    { "\xb8\xc1\xb0\xed",                      0,  15, 1, 43.0f },   //  36 mango
    { "\xc6\xc4\xc0\xce\xbe\xd6\xc7\xc3",      0,  16, 1, 43.0f },   //  37 pineapple
    { "\xba\xb9\xbc\xfe\xbe\xc6",              0,  17, 1, 43.0f },   //  38 peach
    { "\xb5\xfe\xb1\xe2",                      0,  18, 1, 43.0f },   //  39 strawberry
    { "\xc5\xe4\xb8\xb6\xc5\xe4",              0,  19, 1, 43.0f },   //  40 tomato
    { "\xc6\xf7\xb5\xb5",                      0,  20, 1, 43.0f },   //  41 grapes
    { "\xbf\xc0\xb7\xbb\xc1\xf6",              0,  21, 1, 43.0f },   //  42 orange
    { "\xb6\xa5\xc4\xe1",                      0,  22, 1, 43.0f },   //  43 peanut
    { "\xc4\xa1\xc1\xee",                      0,  23, 1, 43.0f },   //  44 cheese
    { "\xb0\xed\xbf\xec\xb4\xd9\xc4\xa1\xc1\xee", 0,  24, 1, 43.0f },   //  45 gouda
    { "\xc4\xab\xb8\xc1\xba\xa3\xb8\xa3",      0,  25, 1, 43.0f },   //  46 camembert
    { "\xc6\xc4\xb8\xb6\xbb\xea\xc4\xa1\xc1\xee", 0,  26, 1, 43.0f },   //  47 parmesan
    { "\xb0\xc7\xc6\xf7\xb5\xb5",              0,  27, 1, 43.0f },   //  48 raisins
    { "\xb0\xf9\xb0\xa8",                      0,  28, 1, 43.0f },   //  49 dried persimmon
    { "\xb8\xb6\xb8\xa3\xb8\xe1\xb7\xce",      0,  29, 1, 43.0f },   //  50 quince
    { "\xb9\xd9\xc4\xed\xbd\xba",              0,  30, 1, 43.0f },   //  51 Bacchus
    { "\xc8\xab\xc2\xf7",                      0,  31, 1, 43.0f },   //  52 black tea
    { "\xb3\xec\xc2\xf7",                      0,  32, 1, 43.0f },   //  53 green tea
    { "\xb5\xfe\xb1\xe2\xc2\xb4",              0,  33, 1, 43.0f },   //  54 strawberry jam
    { "\xb8\xb6\xb8\xd6\xb7\xb9\xc0\xcc\xb5\xe5", 0,  34, 1, 43.0f },   //  55 marmalade
    { "\xc3\xca\xc4\xda\xb7\xbf",              0,  35, 1, 43.0f },   //  56 chocolate
    { "\xb0\xa8\xc0\xda\xb1\xf8",              0,  36, 1, 43.0f },   //  57 potato snack
    { "\xb7\xb9\xc0\xcc\xbc\xc7",              0,  37, 1, 43.0f },   //  58 ration
    { "\xbb\xf7\xb5\xe5\xc0\xa7\xc4\xa1",      0,  38, 1, 43.0f },   //  59 sandwich
    { "\xc4\xbc\xb6\xf3\xb8\xe1",              0,  39, 1, 43.0f },   //  60 caramel
    { "\xb0\xc7\xbb\xa7",                      0,  40, 1, 43.0f },   //  61 hardtack
    { "\xb4\xba\xb6\xf5\xbd\xba",              0,  41, 1, 43.0f },   //  62 nyurans
    { "\xc1\xf8\xc5\xeb\xc1\xa6",              0,  42, 1, 43.0f },   //  63 painkiller
    { "\xc4\xae\xb7\xe7\xbe\xc6",              0,  43, 1, 43.0f },   //  64 Kahlua
    { "\xbc\xd2\xc1\xd6",                      0,  44, 1, 43.0f },   //  65 soju
    { "\xb8\xc6\xc1\xd6",                      0,  45, 1, 43.0f },   //  66 beer
    { "\xc6\xf7\xb5\xb5\xc1\xd6",              0,  46, 1, 43.0f },   //  67 wine
    { "\xb7\xb3",                              0,  47, 1, 43.0f },   //  68 rum
    { "\xc8\xa3\xb9\xda\xbe\xbe",              0,  48, 1, 43.0f },   //  69 pumpkin seeds
    { "\xc7\xd8\xb9\xd9\xb6\xf3\xb1\xe2\xbe\xbe", 0,  49, 1, 43.0f },   //  70 sunflower seeds
    { "\xc4\xed\xc5\xb0",                      0,  50, 1, 43.0f },   //  71 cookie
    { "\xc1\xa9\xb8\xae",                      0,  51, 1, 43.0f },   //  72 jelly
    { "\xbe\xd6\xc7\xc3\xc6\xc4\xc0\xcc",      0,  52, 1, 43.0f },   //  73 apple pie
    { "\xc4\xa1\xc1\xee\xb8\xd3\xc7\xc9",      0,  53, 1, 43.0f },   //  74 cheese muffin
    { "\xc3\xdd\xc4\xda\xc4\xa8\xc4\xed\xc5\xb0", 0,  54, 1, 43.0f },   //  75 chocolate-chip cookie
    { "\xbb\xe7\xba\xea\xb7\xb9",              0,  55, 1, 43.0f },   //  76 sable
    { "\xbe\xc6\xc7\xc1\xb8\xae\xb2\xb2\xb4\xc0", 0,  56, 1, 43.0f },   //  77 africaine
    { "\xbf\xb3",                              0,  57, 1, 43.0f },   //  78 yeot (taffy)
    { "\xba\xd8\xbe\xee\xbb\xa7",              0,  58, 1, 43.0f },   //  79 fish-shaped bun
    { "\xb8\xb7\xb4\xeb\xbb\xe7\xc5\xc1",      0,  59, 1, 43.0f },   //  80 lollipop
    { "\xb9\xf6\xbc\xb8",                      0,  60, 1, 43.0f },   //  81 mushroom
    { "\xb9\xab",                              0,  61, 1, 43.0f },   //  82 radish
    { "\xc4\xc9\xc0\xcc\xc1\xd8\xc8\xc4\xb6\xf3\xc0\xcc\xb5\xe5", 0,  62, 1, 43.0f },   //  83 Cajun fried
    { "\xb7\xce\xbd\xba\xc6\xae\xc4\xa1\xc5\xb2", 0,  63, 1, 43.0f },   //  84 roast chicken
    { "\xb8\xe0\xb5\xf9\xc5\xf8",              0,  85, 1, 43.0f },   //  85 mending tool
    { "\xb8\xae\xc6\xe4\xbe\xee\xc5\xb0\xc6\xae", 0,  86, 1, 43.0f },   //  86 repair kit
    { "54\xc8\xa3\xc7\xd8\xb5\xb6\xc1\xa6",    0,  87, 1, 43.0f },   //  87 antidote No. 54
    { "\xb6\xa5\xc0\xc7\xba\xf1\xbe\xe0",      0,  88, 1, 43.0f },   //  88 earth elixir
    { "\xb9\xb0\xc0\xc7\xba\xf1\xbe\xe0",      0,  89, 1, 43.0f },   //  89 water elixir
    { "\xb9\xd9\xb6\xf7\xc0\xc7\xba\xf1\xbe\xe0", 0,  90, 1, 43.0f },   //  90 wind elixir
    { "\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb\xc3\xad\xc0\xfa", 0,  92, 1, 43.0f },   //  91 elemental charger
    { "\xc7\xef\xb8\xae\xbf\xc0\xc6\xae\xb7\xce\xc7\xc1", 0,  93, 1, 43.0f },   //  92 heliotrope
    { "\xc8\xfb\xc0\xc7\xbe\xbe\xbe\xd1",      0,  94, 1, 43.0f },   //  93 seed of strength
    { "\xba\xd2\xc0\xc7\xba\xf1\xbe\xe0",      0,  91, 1, 43.0f },   //  94 fire elixir
    { "\xb6\xf3\xba\xa5\xb4\xf5",              0,  95, 1, 43.0f },   //  95 lavender
    { "\xb8\xae\xb9\xd9\xc0\xcc\xba\xea\xbd\xba\xc5\xe6", 0,  96, 1, 43.0f },   //  96 revive stone
    { "\xb8\xf0\xb7\xa1\xbd\xc3\xb0\xe8",      0,  97, 1, 43.0f },   //  97 hourglass
    { "\xba\xf1\xc1\xb6\xbe\xee",              0,  98, 1, 43.0f },   //  98 bezoar
    { "\xbc\xb6\xbc\xd2",                      0,  99, 1, 43.0f },   //  99 seomso
    { "\xbc\xbc\xc0\xcc\xc1\xf6",              0, 100, 1, 43.0f },   // 100 sage
    { "\xbf\xa1\xb8\xaf\xbc\xad",              0, 101, 1, 43.0f },   // 101 elixir
};

CBattleItem::CBattleItem()
{
    m_item = -1;
    m_tick = 0;
    m_screenX = 320;
    m_screenY = 240;
    m_illusion = 0;
}

CBattleItem::~CBattleItem()
{
}

// Called once after new: start at the user and remember both fighters by
// (index, side), so that a fighter who leaves the battle is noticed.
void CBattleItem::Init(CBattleActor* user, CBattleActor* target, int item)
{
    m_pos = user->m_pos;
    m_srcIndex = user->m_slot;
    m_srcIsPlayer = user->m_isParty;
    if (m_srcIsPlayer)
        m_ownerSlot = user->m_slot;
    m_dstIndex = target->m_slot;
    m_dstIsPlayer = target->m_isParty;
    m_item = item;
    m_illusion = target->m_hasIllusion;

    // Pick the flight row by the item's key. The table above already
    // holds the key of every row, but the row is found with a chain of
    // 102 compares instead, in table order.
    // Bug: a key that matches no compare silently gets row 42
    // (the orange's), and the chain's own spelling differs from the table
    // for rows 2, 74, 75 and 76. Row 74 is a typo ("pijeu" for "cheese"
    // muffin), so the cheese muffin most likely flies as an orange.
    // Kept as in the game.
    m_row = -1;
    const std::string& key = g_itemTable.m_items[m_item]->m_key;
    if (key == "\xb5\xb9\xb8\xe6\xc0\xcc")        // stone
        m_row = 0;
    else if (key == "\xbe\xc6\xc5\xa9\xb8\xae\xbd\xba") // Acris
        m_row = 1;
    // BUG-BATTLE-021: mistyped item name in battle throw lookup.
    else if (key == "\xc3\xe0\xc1\xa6\xbf\xeb\xc6\xf8\xc1\xd7" || key == "\xc3\xe0\xc1\xa6\xbf\xeb_\xc6\xf8\xc1\xd7")
        m_row = 2;
    else if (key == "\xba\xce\xb8\xde\xb6\xfb")        // boomerang
        m_row = 3;
    else if (key == "\xb4\xd9\xc6\xae")                // dart
        m_row = 4;
    else if (key == "\xbf\xec\xc4\xa1\xb3\xd7")        // uchine
        m_row = 5;
    else if (key == "\xc7\xc1\xb6\xf5\xbd\xc3\xbd\xba\xc4\xab") // francisca
        m_row = 6;
    else if (key == "\xc3\xad\xc5\xa9\xb6\xf7")        // chakram
        m_row = 7;
    else if (key == "\xbc\xf6\xb8\xae\xb0\xcb")        // shuriken
        m_row = 8;
    else if (key == "\xc7\xe6\xb9\xee")                // heolbaet
        m_row = 9;
    else if (key == "\xc5\xb0\xb6\xf3\xbc\xf6")        // kirasu
        m_row = 10;
    else if (key == "\xb8\xf9\xbf\xd5\xb0\xa1")        // mongwangga
        m_row = 11;
    else if (key == "\xbf\xef\xb6\xf3\xbd\xba")        // ulas
        m_row = 12;
    else if (key == "\xc3\xb6\xb1\xb8")                // iron ball
        m_row = 13;
    else if (key == "\xbc\xba\xbc\xf6")                // holy water
        m_row = 14;
    else if (key == "\xb8\xf1\xc5\xb9")                // moktak (wooden bell)
        m_row = 15;
    else if (key == "\xc8\xad\xbf\xb0\xba\xb4")        // fire bottle
        m_row = 16;
    else if (key == "\xc3\xd6\xb7\xe7\xc5\xba")        // tear-gas grenade
        m_row = 17;
    else if (key == "\xb5\xb6\xb9\xf6\xbc\xb8")        // poison mushroom
        m_row = 18;
    else if (key == "\xb8\xf9\xb1\xe2\xc0\xaf")        // monggiyu
        m_row = 19;
    else if (key == "\xbd\xca\xc0\xda\xbc\xae")        // cross stone
        m_row = 20;
    else if (key == "\xb9\xc4\xb6\xf3\xbd\xba")        // mulas
        m_row = 21;
    else if (key == "\xc8\xc6\xc1\xa6\xbf\xac\xbe\xee") // smoked salmon
        m_row = 22;
    else if (key == "\xbc\xf6\xb9\xda")                // watermelon
        m_row = 23;
    else if (key == "\xb0\xa8")                        // persimmon
        m_row = 24;
    else if (key == "\xb7\xb9\xb8\xf3")                // lemon
        m_row = 25;
    else if (key == "\xb7\xb9\xb8\xf0\xb3\xd7\xc0\xcc\xb5\xe5") // lemonade
        m_row = 26;
    else if (key == "\xb8\xe1\xb7\xd0")                // melon
        m_row = 27;
    else if (key == "\xb9\xd9\xb3\xaa\xb3\xaa")        // banana
        m_row = 28;
    else if (key == "\xbb\xe7\xb0\xfa")                // apple
        m_row = 29;
    else if (key == "\xbb\xa7")                        // bread
        m_row = 30;
    else if (key == "\xbd\xb4\xba\xf1\xc4\xab\xc0\xc7\xbf\xad\xb8\xc5") // Shubika's fruit
        m_row = 31;
    else if (key == "\xc3\xbc\xb8\xae")                // cherry
        m_row = 32;
    else if (key == "\xb9\xe8")                        // pear
        m_row = 33;
    else if (key == "\xb1\xd7\xb7\xb9\xc0\xcc\xc7\xc1\xc8\xc4\xb8\xa3\xc3\xf7") // grapefruit
        m_row = 34;
    else if (key == "\xbe\xe7\xb4\xd9\xb7\xa1")        // kiwi
        m_row = 35;
    else if (key == "\xb8\xc1\xb0\xed")                // mango
        m_row = 36;
    else if (key == "\xc6\xc4\xc0\xce\xbe\xd6\xc7\xc3") // pineapple
        m_row = 37;
    else if (key == "\xba\xb9\xbc\xfe\xbe\xc6")        // peach
        m_row = 38;
    else if (key == "\xb5\xfe\xb1\xe2")                // strawberry
        m_row = 39;
    else if (key == "\xc5\xe4\xb8\xb6\xc5\xe4")        // tomato
        m_row = 40;
    else if (key == "\xc6\xf7\xb5\xb5")                // grapes
        m_row = 41;
    else if (key == "\xbf\xc0\xb7\xbb\xc1\xf6")        // orange
        m_row = 42;
    else if (key == "\xb6\xa5\xc4\xe1")                // peanut
        m_row = 43;
    else if (key == "\xc4\xa1\xc1\xee")                // cheese
        m_row = 44;
    else if (key == "\xb0\xed\xbf\xec\xb4\xd9\xc4\xa1\xc1\xee") // gouda
        m_row = 45;
    else if (key == "\xc4\xab\xb8\xc1\xba\xa3\xb8\xa3") // camembert
        m_row = 46;
    else if (key == "\xc6\xc4\xb8\xb6\xbb\xea\xc4\xa1\xc1\xee") // parmesan
        m_row = 47;
    else if (key == "\xb0\xc7\xc6\xf7\xb5\xb5")        // raisins
        m_row = 48;
    else if (key == "\xb0\xf9\xb0\xa8")                // dried persimmon
        m_row = 49;
    else if (key == "\xb8\xb6\xb8\xa3\xb8\xe1\xb7\xce") // quince
        m_row = 50;
    else if (key == "\xb9\xd9\xc4\xed\xbd\xba")        // Bacchus
        m_row = 51;
    else if (key == "\xc8\xab\xc2\xf7")                // black tea
        m_row = 52;
    else if (key == "\xb3\xec\xc2\xf7")                // green tea
        m_row = 53;
    else if (key == "\xb5\xfe\xb1\xe2\xc2\xb4")        // strawberry jam
        m_row = 54;
    else if (key == "\xb8\xb6\xb8\xd6\xb7\xb9\xc0\xcc\xb5\xe5") // marmalade
        m_row = 55;
    else if (key == "\xc3\xdd\xc4\xda\xb7\xbf" || key == "\xc3\xca\xc4\xda\xb7\xbf")        // chocolate
        m_row = 56;
    else if (key == "\xb0\xa8\xc0\xda\xb1\xf8")        // potato snack
        m_row = 57;
    else if (key == "\xb7\xb9\xc0\xcc\xbc\xc7")        // ration
        m_row = 58;
    else if (key == "\xbb\xf7\xb5\xe5\xc0\xa7\xc4\xa1") // sandwich
        m_row = 59;
    else if (key == "\xc4\xbc\xb6\xf3\xb8\xe1")        // caramel
        m_row = 60;
    else if (key == "\xb0\xc7\xbb\xa7")                // hardtack
        m_row = 61;
    else if (key == "\xb4\xba\xb6\xf5\xbd\xba")        // nyurans
        m_row = 62;
    else if (key == "\xc1\xf8\xc5\xeb\xc1\xa6")        // painkiller
        m_row = 63;
    else if (key == "\xc4\xae\xb7\xe7\xbe\xc6")        // Kahlua
        m_row = 64;
    else if (key == "\xbc\xd2\xc1\xd6")                // soju
        m_row = 65;
    else if (key == "\xb8\xc6\xc1\xd6")                // beer
        m_row = 66;
    else if (key == "\xc6\xf7\xb5\xb5\xc1\xd6")        // wine
        m_row = 67;
    else if (key == "\xb7\xb3")                        // rum
        m_row = 68;
    else if (key == "\xc8\xa3\xb9\xda\xbe\xbe")        // pumpkin seeds
        m_row = 69;
    else if (key == "\xc7\xd8\xb9\xd9\xb6\xf3\xb1\xe2\xbe\xbe") // sunflower seeds
        m_row = 70;
    else if (key == "\xc4\xed\xc5\xb0")                // cookie
        m_row = 71;
    else if (key == "\xc1\xa9\xb8\xae")                // jelly
        m_row = 72;
    else if (key == "\xbe\xd6\xc7\xc3\xc6\xc4\xc0\xcc") // apple pie
        m_row = 73;
    // BUG-BATTLE-021: mistyped item names make cheese muffin, chocolate-chip cookie and sable fly as an orange.
    else if (key == "\xc4\xa1\xc1\xee\xb8\xd3\xc7\xc9")
        m_row = 74;
    else if (key == "\xc3\xdd\xc4\xda\xc4\xa8\xc4\xed\xc5\xb0")
        m_row = 75;
    else if (key == "\xbb\xfe\xba\xea\xb7\xb9" || key == "\xbb\xe7\xba\xea\xb7\xb9")
        m_row = 76;
    else if (key == "\xbe\xc6\xc7\xc1\xb8\xae\xb2\xb2\xb4\xc0") // africaine
        m_row = 77;
    else if (key == "\xbf\xb3")                        // yeot (taffy)
        m_row = 78;
    else if (key == "\xba\xd8\xbe\xee\xbb\xa7")        // fish-shaped bun
        m_row = 79;
    else if (key == "\xb8\xb7\xb4\xeb\xbb\xe7\xc5\xc1") // lollipop
        m_row = 80;
    else if (key == "\xb9\xf6\xbc\xb8")                // mushroom
        m_row = 81;
    else if (key == "\xb9\xab")                        // radish
        m_row = 82;
    else if (key == "\xc4\xc9\xc0\xcc\xc1\xd8\xc8\xc4\xb6\xf3\xc0\xcc\xb5\xe5") // Cajun fried
        m_row = 83;
    else if (key == "\xb7\xce\xbd\xba\xc6\xae\xc4\xa1\xc5\xb2") // roast chicken
        m_row = 84;
    else if (key == "\xb8\xe0\xb5\xf9\xc5\xf8")        // mending tool
        m_row = 85;
    else if (key == "\xb8\xae\xc6\xe4\xbe\xee\xc5\xb0\xc6\xae") // repair kit
        m_row = 86;
    else if (key == "54\xc8\xa3\xc7\xd8\xb5\xb6\xc1\xa6") // antidote No. 54
        m_row = 87;
    else if (key == "\xb6\xa5\xc0\xc7\xba\xf1\xbe\xe0") // earth elixir
        m_row = 88;
    else if (key == "\xb9\xb0\xc0\xc7\xba\xf1\xbe\xe0") // water elixir
        m_row = 89;
    else if (key == "\xb9\xd9\xb6\xf7\xc0\xc7\xba\xf1\xbe\xe0") // wind elixir
        m_row = 90;
    else if (key == "\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb\xc3\xad\xc0\xfa") // elemental charger
        m_row = 91;
    else if (key == "\xc7\xef\xb8\xae\xbf\xc0\xc6\xae\xb7\xce\xc7\xc1") // heliotrope
        m_row = 92;
    else if (key == "\xc8\xfb\xc0\xc7\xbe\xbe\xbe\xd1") // seed of strength
        m_row = 93;
    else if (key == "\xba\xd2\xc0\xc7\xba\xf1\xbe\xe0") // fire elixir
        m_row = 94;
    else if (key == "\xb6\xf3\xba\xa5\xb4\xf5")        // lavender
        m_row = 95;
    else if (key == "\xb8\xae\xb9\xd9\xc0\xcc\xba\xea\xbd\xba\xc5\xe6") // revive stone
        m_row = 96;
    else if (key == "\xb8\xf0\xb7\xa1\xbd\xc3\xb0\xe8") // hourglass
        m_row = 97;
    else if (key == "\xba\xf1\xc1\xb6\xbe\xee")        // bezoar
        m_row = 98;
    else if (key == "\xbc\xb6\xbc\xd2")                // seomso
        m_row = 99;
    else if (key == "\xbc\xbc\xc0\xcc\xc1\xf6")        // sage
        m_row = 100;
    else if (key == "\xbf\xa1\xb8\xaf\xbc\xad")        // elixir
        m_row = 101;
    else
        m_row = 42;     // orange
}

// One tick of flight. Returns false when the item is done; the battle
// then removes it.
bool CBattleItem::Update()
{
    CBattleActor* user = g_session.GetBattleObject(m_srcIndex, m_srcIsPlayer);
    CBattleActor* victim = g_session.GetBattleObject(m_dstIndex, m_dstIsPlayer);

    if (victim == NULL || user == NULL)
        return false;
    if (m_illusion) {
        victim = victim->m_illusion;
        if (victim == NULL)
            return false;
    }
    m_screenX = user->m_screenX;
    m_screenY = user->m_screenY;

    switch (g_itemFlight[m_row].arc) {
    case 0:
        // Straight flight at a fixed speed.
        if (m_tick == 0) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xf8\xc1\xf6\xb4\xc2\xbe\xc6\xc0\xcc\xc5\xdb\xb3\xaf\xbe\xc6\xb0\xa1\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("dujinnaaiitmnlaaganncwri.wav");
#endif
            SpawnEffect(g_itemFlight[m_row].effect);
            m_speed = g_itemFlight[m_row].speed;
        }
        FaceTo(victim->m_pos.x, victim->m_pos.z);
        Walk(m_speed);
        if (victim->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        // Arrived (within five steps), or flown too long: use the item.
        if (victim->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xf8\xc1\xf6\xb4\xc2\xbe\xc6\xc0\xcc\xc5\xdb\xb8\xc2\xbe\xd2\xc0\xbb\xb6\xa7\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("dujinnaaiitmmtatuldecwri.wav");
#endif
            g_session.UseItem(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                              m_item, this, m_illusion);
            return false;
        }
        break;
    default:
        // Thrown in an arc: the row's speed is the flight time in ticks,
        // so the step is the distance divided by it, and the item starts
        // upwards (y grows downwards).
        if (m_tick == 0) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xf8\xc1\xf6\xb4\xc2\xbe\xc6\xc0\xcc\xc5\xdb\xb3\xaf\xbe\xc6\xb0\xa1\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("dujinnaaiitmnlaaganncwri.wav");
#endif
            SpawnEffect(g_itemFlight[m_row].effect);
            m_speed = Distance2d(victim->m_pos.x, victim->m_pos.z) / g_itemFlight[m_row].speed;
            m_vel.y = -2.3f;
            m_inAir = 1;
        }
        // Landed before arriving: bounce with half the speed.
        if (!m_inAir) {
            m_vel.y = -m_vel.y / 2.0f;
            m_inAir = 1;
        }
        FaceTo(victim->m_pos.x, victim->m_pos.z);
        Walk(m_speed);
        if (victim->Distance2d(m_pos.x, m_pos.z) >= m_speed) {
            m_pos.x += m_vel.x;
            m_pos.z += m_vel.z;
        }
        Fall(0.55f);
        if (victim->Distance3d(m_pos.x, m_pos.y, m_pos.z) <= m_speed * 5.0f || m_tick > 120) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xf8\xc1\xf6\xb4\xc2\xbe\xc6\xc0\xcc\xc5\xdb\xb8\xc2\xbe\xd2\xc0\xbb\xb6\xa7\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("dujinnaaiitmmtatuldecwri.wav");
#endif
            g_session.UseItem(m_srcIndex, m_srcIsPlayer, m_dstIndex, m_dstIsPlayer,
                              m_item, this, m_illusion);
            return false;
        }
    }

    if (m_tick > 1000)
        return false;
    m_tick++;
    return true;
}

// Slot 10: an item has no animation of its own; its look is the effect
// spawned on the first tick.
void CBattleItem::Slot10()
{
}

// Slot 5. 0x2713 is the target's reply to a hit (a = damage): show a hit
// spark sized by the damage on the target.
void CBattleItem::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CArcturusActor* pActor = (CArcturusActor*)sender;

    switch (msg) {
    case 0x2E:
        CBattleObject::Message(sender, msg, a, b, c);
        break;
    case 0x2713:
        if (pActor == NULL)
            break;
        if (a < 50)
            pActor->SpawnEffect(0xCA);
        else if (a < 100)
            pActor->SpawnEffect(0xCB);
        else
            pActor->SpawnEffect(0xCC);
        break;
    }
}
