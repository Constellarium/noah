// BattleActor.h - the battle object classes.
//
// The class names come from RTTI. Only the members that the reconstructed files
// use are listed. Members below 0x168 are in CBattleObject (its size);
// the rest are listed in CBattleActor by offset.

#ifndef ARC_BATTLEACTOR_H
#define ARC_BATTLEACTOR_H

#include "ArcturusActor.h"

// Battle states.
#define BATTLE_STATE_DOWN   0x272B      // knocked out

// Every fighter and every effect on the field (bullets, spells, skills,
// items). Slots 0 to 12 come from CArcturusActor. 0x168 bytes.
class CBattleObject : public CArcturusActor
{
public:
    CBattleObject();                                        // 004A94F0
    virtual ~CBattleObject();                               // 0: 004A95DF
    // Slot 4 (inline): keep the object.
    virtual bool Update() { return true; }
    // Slot 5: the shared battle message handler.
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
    // Slot 6 (inline): draws nothing.
    virtual void Draw(CRC* rc, CMatrix* view) {}
    virtual void Animate();                                 // 8: 004A9B71
    virtual void Slot10();                                  // 10: 004A9B66, empty
    virtual float Distance3d(float x, float y, float z);    // 11: 004A966F
    virtual float Distance2d(float x, float z);             // 12: 004A95FB

    virtual void Fall(float gravity);                       // 13: 004A9A3C, gravity / follow the ground
    virtual void Integrate();                               // 14: 004A9D29, add the velocity to the position
    virtual void ChangeState(int state);                    // 15: SetState in battle-classes.md
    virtual void DrawSprite(CRC* rc, CMatrix* view);        // 16: 004AA22A
    virtual void DrawShadow(CRC* rc, CMatrix* view, float scale);  // 17: 004AAF83
    virtual void Preload();                                 // 18: 004AA1EF

    // step the sprite frame by the end rule (m_endRule).
    void AdvanceFrame();
    // add to each byte of m_tint, clamped to 0..255.
    void AddTint(int a, int r, int g, int b);
    // start an action with a frame delay and an end rule.
    void SetAnim(int action, int ticksPerFrame, int endRule);
    // show `text` as the object's battle caption (message 3
    // through the game frame).
    void ShowCaption(const char* text);
    // show a damage number over the object (kind 0 white,
    // 1 red, 2 the second digit set), offset by (dx, dy, dz) and by
    // col/row screen cells. Always returns 0.
    int  ShowDamage(int damage, int kind, float dx, float dy, float dz, int col, int row);
    // show battle word `id` (battletext.act action) over the
    // object; returns the new word.
    class CBattleMsg* ShowWord(int id, float dx, float dy, float dz);

    DWORD       m_tint;             // +0x128 colour tint (ARGB), 0xFFFFFFFF = none
    int         m_frameTick;        // +0x12C ticks spent on the current frame
    int         m_endRule;          // +0x130 what happens after the last frame (0 = hold it and finish)
    // +0x134 / +0x138: the state and tick to resume after a hit reaction
    // (the constructor sets 10000, idle).
    int         m_savedState;       // +0x134
    int         m_savedTick;        // +0x138
    int         m_animDone;         // +0x13C the animation has ended
    int         m_hitStop;          // +0x140 ticks to freeze after a hit
    float       m_scaleX;           // +0x144 sprite x scale, 1.0
    float       m_scaleY;           // +0x148 sprite y scale, 1.0
    int         m_shakeTimer;       // +0x14C a general countdown (spell blocked or reflected)
    int         m_shakeSide;        // +0x150 flips every second tick while m_shakeTimer runs
    int         m_backwards;        // +0x154 ping-pong: playing backwards
    int         m_attackWait;       // +0x158 ticks until the next attack frame counts
    int         m_ownerSlot;        // +0x15C party slot of the owner, -1 if none
    int         m_doneTicks;        // +0x160 ticks since the animation ended
    float       m_hitRadius;        // +0x164 collision radius (slots 11 and 12)
};

// A fighter (party member, enemy, summon).
// m_destX/m_destZ (+0x98/+0x9C, from CArcturusActor) are the
// fighter's stand point on the battlefield.
class CBattleActor : public CBattleObject
{
public:
    CBattleActor();                                         // 004AB479
    virtual ~CBattleActor();                                // 004AB62A
    virtual bool Update() = 0;                              // 4: pure (_purecall)
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 004AC46A
    virtual void Draw(CRC* rc, CMatrix* view);              // 6: 004AB687
    virtual void Slot10();                                  // 10: 004ABF89, frame clamp and the m_68 countdown
    virtual void Integrate();                               // 14: 004AC01C
    // Slot 19 (new here): true on the frame an attack lands.
    virtual int  PollAttackFrame();

    // three stubs that return 0.
    int  Stub44C(int, int, int, int, int, int, int, int);
    int  Stub45B(int, int, int, int, int, int, int, int);
    int  Stub46A(int, int, int, int, int, int, int, int);
    // the actor is in a state that ignores script messages.
    bool IsOutOfAction();
    // register the screen box of the current frame for picking.
    void DrawPickBox(CRC* rc, CMatrix* view);

    float         m_gauge;          // +0x168 action gauge, 0 to 100
    BYTE          m_battleOn;       // +0x16C the battle is running (the gauges fill)
    BYTE          m_pad16D[0x170 - 0x16D];
    int           m_hitImmuneTicks; // +0x170 a countdown started by skills
    int           m_174;            // +0x174 0, not read in TU 46
    CVector       m_walkTo;         // +0x178 a point to walk to
    float         m_knockSpeed;     // +0x184 speed while knocked back
    int           m_stuckTicks;     // +0x188 frames the movement was blocked
    int           m_turns;          // +0x18C turns earned (the gauge passed 100)
    int           m_190;            // +0x190 0, not read in TU 46
    int           m_slot;           // +0x194 party slot or enemy index
    int           m_isParty;        // +0x198 1 = party side
    int           m_skillId;        // +0x19C the skill to use
    CBattleActor* m_walkTarget;     // +0x1A0 the actor to walk to (script message 0x2729, ENEMY_WALK_TO)
    CBattleActor* m_target;         // +0x1A4 current target
    int           m_inHitReaction;  // +0x1A8 set when a hit reaction starts; the counter-attack checks read it
    int           m_bounced;        // +0x1AC Integrate hit something this tick
    int           m_1B0;            // +0x1B0 0, not read in TU 46
    int           m_1B4;            // +0x1B4 0, not read in TU 46
    int           m_hasIllusion;    // +0x1B8 an after-image stands in for the actor
    int           m_1BC;            // +0x1BC set to 1 by the summons
    CBattleActor* m_illusion;       // +0x1C0 that after-image (a CBattleIllusion)
    // +0x1C4 / +0x1C8: a spell aimed at the actor is turned back at its
    // caster (message 0x274C) or stopped (0x274B); see CastMagic.
    int           m_reflectMagic;   // +0x1C4
    int           m_blockMagic;     // +0x1C8
    int           m_hitKind;        // +0x1CC set by slot 19: 0 normal, 1 "not", 2 far (004ABF06)
    float         m_gravity;        // +0x1D0 gravity scale for Fall, 1.0 after every state change
    // BUG-BATTLE-045: obstacle-skirting state for battle movement.
    int           m_skirtDir;
    int           m_skirtTicks;
    int           m_clearTicks;
};

struct CCharRecord;

// The party fighter, 0x1F8 bytes. The code is in battle_player.cpp; the
// twelve character classes derived from it are in BattlePlayer.h.
class CBattlePlayer : public CBattleActor
{
public:
    CBattlePlayer();                                        // 00549070
    virtual ~CBattlePlayer();                               // 00549111
    virtual bool Update();                                  // 4: 005496C1
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 0054BA3B
    virtual void Draw(CRC* rc, CMatrix* view);              // 6: 0054B9E1
    virtual int  StateStep(int state);                      // 7: 0054A649
    virtual void Animate();                                 // 8: 0054D396
    virtual void Slot10();                                  // 10: 0054D2D7
    virtual void ChangeState(int state);                    // 15: 00549B40
    virtual void Preload();                                 // 18: 00549200

    // HP / MP below a quarter of the maximum
    bool IsHpLow();
    bool IsBpLow();
    // the saved state of a hit reaction is one that must not
    // be resumed (the hit returns to idle instead).
    bool IsNoResumeState();
    // the shield spark and guard sound of a guarded hit.
    void GuardEffect();

    int          m_charId;          // +0x1D4 its character id
    int          m_menuId;          // +0x1D8 its command menu (battle-ui.md)
    int          m_1DC;             // +0x1DC a counter, cleared by the constructor
    // +0x1E0 / +0x1E4: the HP and MP bar flash timers.
    int          m_hpFlash;
    int          m_bpFlash;
    // +0x1E8 / +0x1EC: the attack kind; a counter-attack sets 1 / 2 or
    // 2 / 2.
    int          m_attackKind;
    int          m_attackSub;
    float        m_jumpDist;        // +0x1F0 the leap of state 0x272E: distance / 64
    CCharRecord* m_char;            // +0x1F4 its character record
};

// 0x1DC bytes: an after-image that soaks hits.
class CBattleIllusion : public CBattleActor
{
public:
    CBattleIllusion();                                      // 004ACC86
    virtual ~CBattleIllusion();                             // 004ACCC9
    virtual bool Update();                                  // 4: 004ACED6
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 004ACFF4
    virtual void Draw(CRC* rc, CMatrix* view);              // 6: 004AD08B
    virtual void Slot10();                                  // 10: 004ACF6D, copy the owner's pose
    void Init(CBattleActor* owner);                         // 004ACCE5

    int           m_hp;             // +0x1D4 hit points (from the owner's record)
    CBattleActor* m_owner;          // +0x1D8
};

// 0x174 bytes: a pop-up battle word.
class CBattleMsg : public CBattleObject
{
    DECLARE_FACTORY(CBattleMsg)
public:
    CBattleMsg();                                           // 004AD0C6
    virtual ~CBattleMsg();                                  // 004AD10C
    virtual bool Update();                                  // 4: 004AD133
    virtual void Draw(CRC* rc, CMatrix* view);              // 6: 004AD1B4
    virtual void Slot10();                                  // 10: 004AD128, empty

    CBattleObject* m_owner;         // +0x168 followed every frame
    int           m_col;            // +0x16C screen offset in 10-unit cells
    int           m_row;            // +0x170
};

// 0x174 bytes: one damage digit.
class CBattleNumber : public CBattleMsg
{
    DECLARE_FACTORY(CBattleNumber)
public:
    CBattleNumber();                                        // 004AD788
    virtual ~CBattleNumber();                               // 004AD7A7
    virtual bool Update();                                  // 4: 004AD7C3
};

class C3dAnimModelRes;
class CRmaRes;

// Recall kinds: 0 Juggler (five copies), 1 Efreet,
// 2 Tiamas (a 3D model), 3 human-faced bird, 4 reaper, 5 guardian
// spirit (heals), 6 Bazerald.
// 20 slots, 0x218 bytes: a summoned helper.
class CBattleRecall : public CBattleActor
{
    // Slots 1 and 2. There is no registrar: the battle creates summons
    // with CArcturusContext::MakeRecall, never by name.
    DECLARE_FACTORY(CBattleRecall)
public:
    CBattleRecall();
    virtual ~CBattleRecall();
    virtual bool Update();                                      // 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5
    virtual void Draw(CRC* rc, CMatrix* view);                  // 6
    virtual void Animate();                                     // 8
    virtual void Slot10();                                      // 10
    virtual void ChangeState(int state);                        // 15
    virtual int  PollAttackFrame();                             // 19

    void SetAnim(int action, int ticksPerFrame, int endRule);
    void Setup(CBattleActor* caster, CBattleActor* other, int kind, int arg);
    bool SplashAt(float radius, int toParty, CVector pos, CBattleActor* except);
    bool Splash(float radius, int toParty, CBattleActor* except);

    int     m_casterSlot;           // +0x1D4 the caster: party slot or enemy index
    int     m_casterIsParty;        // +0x1D8
    int     m_otherSlot;            // +0x1DC the second fighter of Setup
    int     m_otherIsParty;         // +0x1E0
    int     m_arg;                  // +0x1E4 Setup's last argument, never read here
    int     m_1E8;                  // +0x1E8 0, never read here
    int     m_1EC;                  // +0x1EC 10000, never read here
    int     m_1F0;                  // +0x1F0 2300, never read here
    int     m_otherIllusion;        // +0x1F4 the second fighter's m_hasIllusion
    CVector m_1F8;                  // +0x1F8 cleared, never read here
    int     m_kind;                 // +0x204 recall kind, 0 to 6
    C3dAnimModelRes* m_model;       // +0x208 kind 2: the current model
    CRmaRes* m_rma;                 // +0x20C kind 2: the action table
    int     m_modelFrame;           // +0x210 kind 2: the model frame
    int     m_hp;                   // +0x214 hit points, 100
};

#endif // ARC_BATTLEACTOR_H
