// FieldEnemy.h - CFieldEnemy, the 2D enemy that walks on the field map
// (script name "enemy").

#ifndef ARC_FIELDENEMY_H
#define ARC_FIELDENEMY_H

#include "ArcturusActor.h"
#include "ScriptLines.h"

class CFieldEnemy : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CFieldEnemy)      // registrar 00E02EC8
public:
    CFieldEnemy();                          // 0046BFD4
    virtual ~CFieldEnemy();                 // 0046C041

    virtual bool Update();                  // slot 4, 0046C300
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
                                            // Slot 5
    virtual int  StateStep(int state);      // slot 7, 0046C109
    virtual void Animate();                 // slot 8, 0046C429
    // Slot 9 is empty, so a field enemy is never a pick target.
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);

    CIfStack m_enemyIfStack;            // +0x128 if stack, built and freed, not used here
    // +0x158 to +0x164: the record's four floats from +0xA4, stored as
    // integers by the map loader. Nothing reads them.
    int          m_158;                     // +0x158
    int          m_15C;                     // +0x15C
    int          m_160;                     // +0x160
    int          m_164;                     // +0x164
    int          m_enterLine;               // +0x168 ::Enter, or -1 (set by the map loader)
    int          m_touched;                 // +0x16C 1 once touched or disabled
};

#endif // ARC_FIELDENEMY_H
