// Effect2d.h - the small 2D effect actors: emotion icons, speech
// balloon anchors and after-images.

#ifndef ARC_EFFECT2D_H
#define ARC_EFFECT2D_H

#include "ArcturusActor.h"

// An emotion icon over an actor (system/emotion.spr, one act action
// per emotion). Factory name `effectspr`.
class CEffectSpr : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CEffectSpr)       // registrar 00E029B0
public:
    CEffectSpr();                   // 0046F929
    virtual ~CEffectSpr();          // 0046F983

    virtual bool Update();                      // slot 4, 0046F99F
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5, 0046FAAB
    // An icon is never a mouse pick target.
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);

    int      m_emotion;             // +0x128 act action: which emotion
    int      m_12C;                 // +0x12C mode: 0 follows the owner; any other value stays put and never expires
    int      m_lifetime;            // +0x130 ticks (100 from the ctor)
    CArcturusActor* m_owner;        // +0x134 the actor it sits on (its m_emotion points back here)
};

// A speech balloon anchor. The text is drawn from the game frame's list.
// Factory name `sysexcrowd`.
class CSysexCrowd : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CSysexCrowd)      // registrar 00E02860
public:
    CSysexCrowd();                  // 0046FBBF
    virtual ~CSysexCrowd();         // 0046FC5A

    virtual bool Update();                      // slot 4, 0046FCB1
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5, 0046FDBA
    // Draws nothing; projects the anchor to the screen point the frame
    // draws the text at.
    virtual void Draw(CRC* rc, CMatrix* view);
    // Never a mouse pick target.
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);

    int      m_lifetime;            // +0x128 ticks (100 from the ctor)
    int      m_kind;                // +0x12C argument 2 of the message
    int      m_textX;               // +0x130 screen point, 320/240 until drawn
    int      m_textY;               // +0x134
    std::string m_text;             // +0x138
    CArcturusActor* m_owner;        // +0x148
};

// One after-image of a moving actor, spawned by the world context's
// afterimage pass. No script name.
class CBlurActor : public CArcturusActor
{
    DECLARE_FACTORY(CBlurActor)
public:
    CBlurActor();                   // 0046FEE6
    virtual ~CBlurActor();          // 0046FF0F

    virtual bool Update();                      // slot 4, 0046FF2B
    virtual void Draw(CRC* rc, CMatrix* view);  // slot 6, 00470046
    // No animation of its own.
    virtual void Animate() {}

    // Copy the source's sprite, place and pose, and take its afterimage
    // colour and length.
    void CopyFrom(CArcturusActor* src);

    DWORD    m_colour;              // +0x128 ARGB; the alpha fades to 0 over m_afterLength ticks
};

#endif // ARC_EFFECT2D_H
