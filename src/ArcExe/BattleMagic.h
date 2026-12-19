// BattleMagic.h - CBattleMagic, a spell in battle, and CBattleMagicSpike,
// the ground spike some spells raise.

#ifndef ARC_BATTLEMAGIC_H
#define ARC_BATTLEMAGIC_H

#include "BattleActor.h"
#include "Effect.h"

class CBattleMagicSpike;
struct C3dGroundCell;


// The effect pair of every spell: e[0] is the effect on the spell
// object, e[1] the second effect (on the user, or a later stage;
// 209 = none). Phase 1 of spells 0x2B and 0x2D uses e[1] too.
struct CMagicEffectPair
{
    int e[2];       // [0] main effect, [1] second effect
};
extern CMagicEffectPair g_magicEffects[62];

class CBattleMagic : public CBattleObject
{
    // There is no registrar: the battle creates spells with new, never
    // by name.
    DECLARE_FACTORY(CBattleMagic)
public:
    CBattleMagic();
    virtual ~CBattleMagic();
    void Init(CBattleActor* user, CBattleActor* target, int spell, int delay);
    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5
    virtual void Draw(CRC* rc, CMatrix* view);                  // slot 6
    virtual void Slot10();                                      // slot 10, empty

    // Hit every fighter of one side (side != 0: the party) within
    // `radius` of the spell, or of `pos`, except `exclude`. With
    // skipBosses, the special bosses are left out. True if any was hit.
    bool Splash(float radius, int side, CBattleActor* exclude, bool skipBosses);
    bool SplashAt(float radius, int side, CVector pos, CBattleActor* exclude,
                  bool skipBosses);

    int  m_srcIndex;                // +0x168 user: party slot or enemy index
    int  m_srcIsPlayer;             // +0x16C
    int  m_dstIndex;                // +0x170 target, the same pair
    int  m_dstIsPlayer;             // +0x174
    int  m_spell;                   // +0x178 spell id (0 .. 0x3C)
    int  m_delay;                   // +0x17C frames before the spell acts
    int  m_hits;                    // +0x180 hits so far
    int  m_countdown;               // +0x184 frames left (10000 at start)
    int  m_lifetime;                // +0x188 frames, -1 = until it ends itself
    CBattleMagicSpike* m_spike;     // +0x18C the spike it raised, if any
    int  m_illusion;                // +0x190 aimed at the target's after-image
    CVector m_point;                // +0x194 a fixed point (start, centre)
    int  m_phase;                   // +0x1A0 stage of a multi-stage spell
    int  m_1A4;                     // +0x1A4 cleared, never read
    CVector m_1A8;                  // +0x1A8 never used
    CVector m_1B4;                  // +0x1B4 never used
    float m_baseAngle;              // +0x1C0 swinging spells: centre angle
    float m_angleStep;              // +0x1C4 degrees per frame
    float m_radius;                 // +0x1C8 circling spells: the radius
};

class CBattleMagicSpike : public CBattleObject
{
    DECLARE_FACTORY(CBattleMagicSpike)
public:
    CBattleMagicSpike();
    virtual ~CBattleMagicSpike();
    bool Init(CBattleMagic* owner);
    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5
    virtual void Slot10();                                      // slot 10, empty
    void Restore();
    void MeshChanged();

    CBattleMagic*  m_owner;         // +0x168 cleared by message 0x3F
    C3dGroundCell* m_cells[4];      // +0x16C the four tiles around the corner
    float          m_saved[4];      // +0x17C their old corner heights
    float          m_baseY;         // +0x18C ground height at the spike
    int            m_cellX;         // +0x190 the corner, in tiles
    int            m_cellZ;         // +0x194
    float          m_lift;          // +0x198 how far the corner is raised
    float          m_liftSpeed;     // +0x19C
};

#endif // ARC_BATTLEMAGIC_H
