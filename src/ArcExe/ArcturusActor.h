// ArcturusActor.h - CArcturusActor, the base of the game's 2D field and
// battle actors. Script name "arcturusactor".

#ifndef ARC_ARCTURUSACTOR_H
#define ARC_ARCTURUSACTOR_H

#include "Actor2d.h"
#include "ScriptLines.h"
#include <list>

class CArcturusEffect;
class CEffectSpr;
class CSysexCrowd;
class CArcturusContext;
class CArcturusEffect;
class CArcturusFrame;

// The running game frame (ArcturusFrame.h).
extern CArcturusFrame* g_gameFrame;     // 006BA690

// Show a modal error box with this text (used for data errors).
void __fastcall ShowError(const char* text);

// A random number 0 .. n-1; 0 for n == 0.
inline int __fastcall Rand(int n)
{
    if (n == 0)
        return 0;
    return rand() % n;
}

inline float __stdcall RadToDeg(float rad)
{
    return rad / 3.141592f * 180.0f;
}

class CArcturusActor : public C2dActor
{
    DECLARE_FACTORY_NAMED(CArcturusActor)  // registrar 00E033B8, slots 1 and 2
public:
    CArcturusActor();                   // 00468BDB
    virtual ~CArcturusActor();          // 00468DBD, slot 0 via 00470BD0
    // The shared message handler (position, angle, speed, emotion and
    // so on).
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    // The shared sprite draw (only while m_visible).
    virtual void Draw(CRC* rc, CMatrix* view);
    virtual void AddPickRect(float x0, float x1, float y0, float y1, int flag);  // 0046A17F (registers a mouse pick rectangle, see field-player.md)
    // An empty per-tick hook here; the battle classes use it as their
    // animation tick.
    virtual void Slot10() {}
    // Slots 11 and 12: distance from the actor to a point. The battle
    // classes override both to subtract their collision radius.
    virtual float Distance3d(float x, float y, float z);    // 0046911D
    virtual float Distance2d(float x, float z);             // 004690D7

    // Enter a state and restart its tick count.
    void SetState(int state)
    {
        m_state = state;
        m_tick = 0;
    }

    CArcturusFrame* GetFrame() { return g_gameFrame; }

    int  PickDirection(float angle);        // 00468F1E
    int  PickDirectionB(float angle);       // 00468F7F
    void FaceTo(float x, float z);          // 00469025
    void Walk(float speed);                 // 0046918E
    void MoveWithCollision();               // 0046926F
    void ApplyGravity(float gravity);       // 0046957B
    void PlayFootstep(int action, int frame);   // 00469FCC, tile sounds
    // Switch the afterimage trail on or off (message 43).
    void SetAfterimage(int on, int length, int colour);
    // The attack-timing event of the current frame: 1
    // attacktime.atk, 2 attacktime.not, 3 attacktime.far, 0 none.
    int  GetAttackEvent();
    // Create effect number id, owned by this actor, and return it.
    CArcturusEffect* SpawnEffect(int id);
    // The vector from the actor's position toward p, with
    // length len (moveaccel).
    CVector VectorTo(CVector p, float len);
    // The context of the running frame (g_gameFrame's world).
    CArcturusContext* GetWorld();

    int         m_visible;          // +0x60 drawn only when set (0046A1C0)
    int         m_is3d;             // +0x64 set to 1 by the 3dmodel constructor
    DWORD       m_68;       // +0x68 flash countdown: 15 on a hit, 2 while under the target cursor; suggested rename: m_flashTimer, but changed optimized builds
                                    // unsigned (the 3D enemies compare it with jbe)
    std::string m_name;             // +0x6C actor name (error messages)
    float       m_groundY;          // +0x7C ground height under the actor
    int         m_ticksPerFrame;    // +0x80
    int         m_initLine;         // +0x84 label run by message 11, -1 for none
    float       m_speed;            // +0x88
    int         m_screenX;          // +0x8C screen position (320, 240 = centre)
    int         m_screenY;          // +0x90
    int         m_94;         // +0x94, set to 1 by the constructors; suggested rename: m_shadowOn, but changed optimized builds
    float       m_destX;            // +0x98 walk target
    float       m_destZ;            // +0x9C
    int         m_baseAction;       // +0xA0 first action of the direction set
    int         m_prevAction;       // +0xA4 last tick's base action (footsteps)
    int         m_prevFrame;        // +0xA8 last tick's frame (footsteps)
    int         m_afterimage;       // +0xAC afterimage trail on (SetAfterimage)
    int         m_afterLength;      // +0xB0 its length, 20 by default
    DWORD       m_afterColour;      // +0xB4 its colour, 0xFFFFFF by default
    CEffectSpr* m_emotion;          // +0xB8 the emotion icon over the actor (effects.md)
    CSysexCrowd* m_balloon;         // +0xBC the speech balloon anchor
    std::string m_baseSpr;          // +0xC0 sprite and animation that
    std::string m_baseAct;          // +0xD0 message 26 goes back to
    CIfStack m_lines;         // +0xE0 the actor's if stack; suggested rename: m_ifStack, but changed optimized builds
    int         m_battleLine;       // +0x110 ::Battle label line (field enemies, callbattle)
    int         m_eventLine;        // +0x114 ::Event label line (field enemies)
    int         m_idleCount;        // +0x118 idle tick counter (CVillager)
    // +0x11C effects spawned by this actor (SpawnEffect); each is told
    // 0x273C when the actor goes, and removes itself with message 46.
    std::list<CArcturusEffect*> m_children;
};

#endif // ARC_ARCTURUSACTOR_H
