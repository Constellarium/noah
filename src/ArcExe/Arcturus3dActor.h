// Arcturus3dActor.h - CArcturus3dActor, a map model with a script
// (script name "arcturus3dactor").

#ifndef ARC_ARCTURUS3DACTOR_H
#define ARC_ARCTURUS3DACTOR_H

#include "Actor3d.h"
#include "ArcturusFrame.h"

class CArcturus3dActor : public C3dActor
{
    DECLARE_FACTORY_NAMED(CArcturus3dActor)     // registrar 00470CD0
public:
    CArcturus3dActor();                         // 0046AFF8
    virtual ~CArcturus3dActor();                // 0046B065

    virtual void Reset();                       // slot 3, 0046B0BC: state 8
    // Slot 4: run a delayed script line, then the state step.
    virtual bool Update();
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
                                                // Slot 5
    // Slot 6: C3dActor::Draw, and also registers the model as a pick
    // rectangle when it has an ::Action line.
    virtual void Draw(CRC* rc, CMatrix* view);
    // Slot 7: run one frame of state `state`. Returns 0 to be deleted.
    virtual int  StateStep(int state);

    void SetState(int state)
    {
        m_state = state;
        m_timer = 0;
    }
    CArcturusFrame* GetFrame() { return g_gameFrame; }

public:
    CIfStack             m_lines;         // +0x21C the model's if stack; suggested rename: m_ifStack, but changed optimized builds
    int                      m_initLine;        // +0x24C ::Init, or -1
    int                      m_actionLine;      // +0x250 ::Action, or -1
    int                      m_msgLine;         // +0x254 ::Msg, or -1
    int                      m_animFrame;       // +0x258 animation position (x80 per frame)
    int                      m_animFrom;        // +0x25C start of the clip played backwards (state 9)
    int                      m_animTo;          // +0x260 end of the clip played forwards (state 7)
    int                      m_state;           // +0x264
    int                      m_timer;           // +0x268 frames in this state
    int                      m_delayLine;       // +0x26C script line to run later
    int                      m_storedLine;      // +0x270 script line kept by message 12, run by 13
    int                      m_delay;           // +0x274 after this many frames
    int                      m_delayPending;    // +0x278
};

#endif // ARC_ARCTURUS3DACTOR_H
