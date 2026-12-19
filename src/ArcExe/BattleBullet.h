// BattleBullet.h - CBattleBullet, an arrow or other shot in flight.

#ifndef ARC_BATTLEBULLET_H
#define ARC_BATTLEBULLET_H

#include "BattleActor.h"

class CBattleBullet : public CBattleObject
{
    // No registrar: the battle creates bullets with new, never by name.
    DECLARE_FACTORY(CBattleBullet)
public:
    CBattleBullet();
    virtual ~CBattleBullet();

    void Init(CBattleActor* src, CBattleActor* dst, int kind);

    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5
    virtual void Slot10();                                      // slot 10, empty

    int  m_srcIndex;                // +0x168 shooter: party slot or enemy index
    int  m_srcIsPlayer;             // +0x16C
    int  m_dstIndex;                // +0x170 target, the same pair
    int  m_dstIsPlayer;             // +0x174
    int  m_kind;                    // +0x178 passed on to the hit
    int  m_illusion;                // +0x17C aimed at the target's after-image
};

#endif // ARC_BATTLEBULLET_H
