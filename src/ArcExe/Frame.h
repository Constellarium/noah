// Frame.h - CFrame, the base class of a top-level scene (title, logo,
// movie, world map, the field).
//
// The scene manager builds a frame from its prototype, stores a view and
// a context, and then calls Begin, Run (the scene's main loop) and End
// in turn.

#ifndef ARC_FRAME_H
#define ARC_FRAME_H

#include "Object.h"

class CActor;
class CView;
class CContext;

class CFrame : public CObject
{
    DECLARE_FACTORY(CFrame)     // slots 1 Create (0043AA00), 2 IsKindOf (0043AA70)

public:
    CFrame();                   // 0043A70D
    virtual ~CFrame();          // 0043A77E, slot 0 via 0043AAA0

    void Stop();                // 0043A846: make Run return

    virtual void Begin();       // slot 3, 0043A85B
    virtual void Run();         // slot 4, 0043A8EA
    virtual void End();         // slot 5, 0043A8FF
    // Slot 6, the message handler. Empty here; CArcturusFrame handles
    // the battle messages.
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c) {}

    CContext* GetContext() { return m_context; }   // 00401FB0
    // Folded with every other function that returns the member at +4.
    CView* GetView() { return m_view; }

public:
    CView*      m_view;         // +0x04, owned
    CContext*   m_context;      // +0x08, owned
    int         m_running;      // +0x0C, cleared by Stop
    std::string GetScript() { return m_script; }

    std::string m_script;       // +0x10, world setup script run by Begin
};

#endif // ARC_FRAME_H
