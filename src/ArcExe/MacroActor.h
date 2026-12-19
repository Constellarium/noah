// MacroActor.h - CMacroActor, the script-driven 2D actor of cutscenes
// (script name "macroactor").

#ifndef ARC_MACROACTOR_H
#define ARC_MACROACTOR_H

#include "ArcturusActor.h"

class CMacroActor : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CMacroActor)
public:
    CMacroActor();
    virtual ~CMacroActor();

    virtual void Reset();                                       // slot 3
    virtual bool Update();                                      // slot 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    virtual int  StateStep(int state);                          // slot 7
    virtual void Animate();                                     // slot 8
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);      // slot 9

    std::string m_channelId;        // +0x128, not used by this file
    int         m_lookMode;         // +0x138 0/2: 8-way, 1/3: turn the head, 4: fixed
    int         m_writeBack;        // +0x13C the channel's write-back flag (StartMacro 004832A3)
    float       m_lookAngle;        // +0x140 direction to the actor it faces
    float       m_bodyAngle;        // +0x144 body facing in look mode 1
    BYTE        m_pad148[0x14C - 0x148];
};

#endif // ARC_MACROACTOR_H
