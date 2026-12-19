// Player.h - CPlayer and CPartyPlayer, the party on a field map (the
// leader the player steers, and the members that follow it).

#ifndef ARC_PLAYER_H
#define ARC_PLAYER_H

#include <list>
#include "ArcturusActor.h"

struct CCharRecord;

// One frame of the leader's movement. The leader adds one record a
// frame at the front of its list while it moves, so the oldest record
// is the back; each follower plays the records of the actor in front of
// it back with a delay.
struct CTrail
{
    CVector pos;                    // +0x00
    CVector rot;                    // +0x0C
    CVector vel;                    // +0x18
    int     tick;                   // +0x24
    int     state;                  // +0x28
    float   targetFacing;           // +0x2C
    float   facing;                 // +0x30
    float   groundY;                // +0x34
    int     inAir;                  // +0x38
};

// Script name "player". The party leader.
class CPlayer : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CPlayer)
public:
    CPlayer();
    virtual ~CPlayer();

    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    virtual int  StateStep(int state);                          // slot 7
    virtual void Animate();                                     // slot 8
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);

    // Fall, land, or step down onto the ground.
    void Gravity();
    // The damage floors (cell types 2 and 3).
    void FloorDamage();

    float       m_targetFacing;     // +0x128 the facing it turns towards
    float       m_facing;           // +0x12C the facing it shows
    int         m_blink;            // +0x130 blink countdown after a hit
    int         m_scripted;         // +0x134 a script moves it (msg 0xC)
    int         m_hitStun;          // +0x138 frames it cannot act
    std::list<CTrail*> m_trail;     // +0x13C its moves, for the follower
    CPlayer*    m_follower;         // +0x148 the next party member
    CCharRecord* m_char;            // +0x14C its character record
    float       m_inputAngle;       // +0x150 the steering direction
};

// Script name "partyplayer". A party member that follows m_leader.
class CPartyPlayer : public CPlayer
{
    DECLARE_FACTORY_NAMED(CPartyPlayer)
public:
    CPartyPlayer();
    virtual ~CPartyPlayer();

    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    virtual void Animate();                                     // slot 8

    CPlayer*    m_leader;           // +0x154 the actor it follows
};

// g_talking is set while the leader's interaction call runs.
// g_partyDirty is set by a script command that changed the party during
// that call; the leader then ends its tick.
extern int g_talking;
extern int g_partyDirty;

// The field command `actionmode`; followers are hidden while it is set.
extern int g_actionMode;

#endif // ARC_PLAYER_H
