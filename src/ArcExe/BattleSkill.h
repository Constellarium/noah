// BattleSkill.h - CBattleSkill, a skill (special move) in battle.

#ifndef ARC_BATTLESKILL_H
#define ARC_BATTLESKILL_H

#include "BattleActor.h"

class CBattleSkill : public CBattleObject
{
    // No registrar: the battle creates skills with new, never by name.
    DECLARE_FACTORY(CBattleSkill)
public:
    CBattleSkill();
    virtual ~CBattleSkill();

    void Init(CBattleActor* user, CBattleActor* target, int skill);

    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5
    virtual void Draw(CRC* rc, CMatrix* view);                  // slot 6
    virtual void Slot10();                                      // slot 10, empty

    // Hit every fighter of one side (side != 0: the party) within
    // `radius` of the skill, except `exclude` and fighters that are
    // down or gone. True if any was hit.
    bool Splash(float radius, int side, CBattleActor* exclude);

    int  m_srcIndex;                // +0x168 user: party slot or enemy index
    int  m_srcIsPlayer;             // +0x16C
    int  m_dstIndex;                // +0x170 target, the same pair
    int  m_dstIsPlayer;             // +0x174
    int  m_skill;                   // +0x178 skill id
    int  m_17C;                     // +0x17C
    int  m_illusion;                // +0x180 aimed at the target's after-image
};

#endif // ARC_BATTLESKILL_H
