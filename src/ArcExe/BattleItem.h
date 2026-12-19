// BattleItem.h - CBattleItem, an item thrown or used in battle.

#ifndef ARC_BATTLEITEM_H
#define ARC_BATTLEITEM_H

#include "BattleActor.h"

// One row of the item-flight table g_itemFlight. The code never reads
// `name`: Init picks the row with its own chain of name compares.
struct ItemFlight
{
    char  name[16];     // +0x00 the item key the row was written for
    int   reserved;     // +0x10 always 0
    int   effect;       // +0x14 effect spawned on the first tick
    int   arc;          // +0x18 0 = flies straight, 1 = thrown in an arc
    float speed;        // +0x1C straight: units per tick; arc: ticks of flight
};

class CBattleItem : public CBattleObject
{
    // No registrar: the battle creates items with new, never by name.
    DECLARE_FACTORY(CBattleItem)
public:
    CBattleItem();
    virtual ~CBattleItem();

    void Init(CBattleActor* user, CBattleActor* target, int item);

    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5
    virtual void Slot10();                                      // slot 10, empty

    int  m_srcIndex;                // +0x168 user: party slot or enemy index
    int  m_srcIsPlayer;             // +0x16C
    int  m_dstIndex;                // +0x170 target, the same pair
    int  m_dstIsPlayer;             // +0x174
    int  m_item;                    // +0x178 item id
    int  m_row;                     // +0x17C row of g_itemFlight
    int  m_illusion;                // +0x180 aimed at the target's after-image
};

#endif // ARC_BATTLEITEM_H
