// Villager.h - CVillager, CDove and CCrow, the sprites placed on a field
// map (villagers and birds).

#ifndef ARC_VILLAGER_H
#define ARC_VILLAGER_H

#include "ArcturusActor.h"

// Script name "villager". Every placed sprite that is not a bird.
class CVillager : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CVillager)
public:
    CVillager();
    virtual ~CVillager();

    virtual void Reset();                                       // slot 3
    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    virtual int  StateStep(int state);                          // slot 7
    virtual void Animate();                                     // slot 8

    // Move by the velocity; in state 1 stay inside the leash box around
    // the home point.
    void MoveInLeash();

    int         m_faceTalker;       // +0x128 turn to whoever talks to it
    int         m_kind;             // +0x12C sprite layout (villagers.md)
    float       m_leashX;           // +0x130 half-width of the leash box
    float       m_134;              // +0x134 cleared, not used here
    float       m_leashZ;           // +0x138 half-depth of the leash box
    float       m_13C;              // +0x13C cleared, not used here
    int         m_talkLine;         // +0x140 line of ::Talk, -1 none
    int         m_walkLine;         // +0x144 line of ::Walk, -1 none
    int         m_msgLine;          // +0x148 line of ::Msg, -1 none
    int         m_nextLine;         // +0x14C label run when a wait ends
    int         m_msgDLine;         // +0x150 label of message 0xD
    float       m_homeX;            // +0x154 home point of the leash
    float       m_homeZ;            // +0x158
    int         m_delay;            // +0x15C ticks of state 4
    int         m_talking;          // +0x160
    int         m_interrupted;      // +0x164 skip the next end of talk
    int         m_loopLine;         // +0x168 label that state 0 runs
};

// Script name "dove": flies off when the player comes near.
class CDove : public CVillager
{
    DECLARE_FACTORY_NAMED(CDove)
public:
    CDove();
    virtual ~CDove();

    virtual bool Update();
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    virtual int  StateStep(int state);
    virtual void Animate();
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);
};

// Script name "crow": like the dove, with its own flight.
class CCrow : public CVillager
{
    DECLARE_FACTORY_NAMED(CCrow)
public:
    CCrow();
    virtual ~CCrow();

    virtual void Reset();
    virtual bool Update();
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    virtual int  StateStep(int state);
    virtual void Animate();
};

#endif // ARC_VILLAGER_H
