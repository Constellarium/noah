// BattleEnemy.h - the battle enemy classes.

#ifndef ARC_BATTLEENEMY_H
#define ARC_BATTLEENEMY_H

#include "BattleActor.h"

// The monster states used by the reconstructed files.
#define ENEMY_IDLE      0x2710
#define ENEMY_APPROACH  0x2711
#define ENEMY_ATTACK    0x2712
#define ENEMY_STEP_BACK 0x2713      // after a melee swing, walk back from the target
#define ENEMY_HIT       0x2714      // knocked back
#define ENEMY_HIT2      0x2715
#define ENEMY_DYING     0x2718
#define ENEMY_MAGIC     0x2719      // a magic order (battle message 0x2727, type 9)
#define ENEMY_MOVE      0x271A      // walk to m_destX/m_destZ (order type 2)
#define ENEMY_SKILL     0x2722      // a skill order (type 10)
#define ENEMY_272C      0x272C      // a hit-stop state entered from message 0x2724
#define ENEMY_272F      0x272F      // a one-shot animation, then idle
#define ENEMY_WALK_TO   0x2730      // walk to an actor (the move2 script command)
#define ENEMY_FROZEN    0x274B      // 1200 ticks tinted blue, entered from message 0x2745
#define ENEMY_STUNNED   0x274C      // 500 ticks with the gauge held at 1, after ENEMY_274D
#define ENEMY_274D      0x274D
#define ENEMY_WARPED    0x2750      // Dimension Hole: tinted, stretched, faded, then removed
#define ENEMY_CAST      0x2751      // the cast (first skill state)
#define ENEMY_CAST2     0x2752      // the second skill state
#define ENEMY_CAST3     0x2753      // the third skill state
#define ENEMY_CAST4     0x2754      // the fourth skill state
#define ENEMY_CAST5     0x2755      // the fifth skill state
#define ENEMY_RUSH1     0x2759      // run at the target, then ENEMY_CAST
#define ENEMY_RUSH2     0x275A      // run at the target, then ENEMY_CAST2
#define ENEMY_RUSH3     0x275B      // run at the target, then ENEMY_CAST3
#define ENEMY_RUSH4     0x275C      // run at the target, then ENEMY_CAST4
#define ENEMY_GONE      0x2760

// Battle messages whose ids are also the state ids above. Message()
// cases and Message() calls use these names; ChangeState and StateStep
// use the state names.
#define MSG_MELEE_HIT         0x2712  // a melee blow hit this actor
#define MSG_HIT_LANDED        0x2713  // to the attacker: its blow landed
#define MSG_ATTACK_PARRIED    0x2714  // to the attacker: its blow was parried
#define MSG_FULL_HEAL         0x2722  // refill HP to the maximum
#define MSG_SET_MAGIC_BLOCK   0x274B  // the target stopped the spell
#define MSG_SET_MAGIC_REFLECT 0x274C  // the target turned the spell back

class C3dAnimModelRes;
class CRmaRes;
class CRC;
class CMatrix;

struct CEnemyRecord;

// Every monster. Slot 4 (Update) is pure.
class CBattleEnemy : public CBattleActor
{
public:
    CBattleEnemy();                                             // 004AE410
    virtual ~CBattleEnemy();                                    // 004AE4BB
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 004AF665
    virtual void Draw(CRC* rc, CMatrix* view);                  // 6: 004AF5EB
    virtual int  StateStep(int state);                          // 7: 004AEA87
    virtual void ChangeState(int state);                        // 15: 004AE5B8
    // Slot 20, new here and empty: draw the timeline icon.
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big) {}

    bool IsNoResumeState();         // 004AE53E: m_savedState cannot be resumed

    CEnemyRecord* m_data;           // +0x1D4 its record E(k) in g_session (Session.h)
    float       m_captionZoom;      // +0x1D8 #captionZoom
    float       m_apCaptionZoom;    // +0x1DC #apCaptionZoom
    float       m_wanderX;          // +0x1E0 / +0x1E4 the random offset of the
    float       m_wanderZ;          //        wander state ENEMY_272C (004AEA87)
    int         m_1E8;              // +0x1E8 1 for the 3D flyers
    BYTE        m_useSkill;         // +0x1EC cast state: 1 = skill, 0 = spell
    BYTE        m_pad1ED[0x1F0 - 0x1ED];
    int         m_stunDeltaY;       // +0x1F0 #stunEffectDeltaY
    float       m_shadowScale;      // +0x1F4
    int         m_dyingCount;       // +0x1F8 times ENEMY_DYING was entered; removed once it is above 3

    // HP / BP below a quarter of the maximum.
    bool IsHpLow();
    bool IsBpLow();
};

// The base of the walking sprite monsters (CBattleWildBoar and 13 others).
class CBattleGroundEnemy : public CBattleEnemy
{
public:
    CBattleGroundEnemy();                                       // 004B0494
    virtual ~CBattleGroundEnemy();                              // 004B04B3
    virtual bool Update();                                      // 4: 004B04CF
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 004B0747
};

// The base of the flying sprite monsters
// (CBattleDragonFly, CBattleBurningSword, ...). y grows downwards, so
// "above the ground" is a smaller y.
class CBattleFlyingEnemy : public CBattleEnemy
{
public:
    CBattleFlyingEnemy();                                       // 004B0778
    virtual ~CBattleFlyingEnemy();                              // 004B07C8
    virtual bool Update();                                      // 4: 004B07E4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 004B0C7A
    virtual void ChangeState(int state);                        // 15: 004B0A73
    virtual void Hover();                                       // 21 (new): 004B0AC3

    int         m_downTimer;        // +0x1FC ticks left knocked down (falling)
    float       m_hoverHeight;      // +0x200 height above the ground, 15.5
};

// The shared base of the 3D (.rsm model) monsters.
// Abstract: Update is pure (_purecall in the vtable).
class CBattleEnemy3d : public CBattleEnemy
{
public:
    CBattleEnemy3d();
    virtual ~CBattleEnemy3d();
    virtual bool Update() = 0;                                  // 4
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5
    virtual void Draw(CRC* rc, CMatrix* view);                  // 6
    virtual int  StateStep(int state);                          // 7
    virtual void Animate();                                     // 8
    virtual void Slot10();                                      // 10
    virtual void ChangeState(int state);                        // 15
    virtual int  PollAttackFrame();                             // 19
    virtual void DrawTimelineIcon(CRC* rc, int x, int y, int big);  // 20

    // Helpers for the per-monster code.
    void FaceTo(float x, float z);
    void SetAnim(int action, int ticksPerFrame, int endRule);
    void Fade(int step);
    void IdleTargeting();
    bool MeleeState();
    void HitReaction(float gain, float div);
    void SkillStart(int ticks);
    void CastState();
    void DrawPickBox(CRC* rc, CMatrix& world);

    int     m_modelFrame;           // +0x1FC the model frame
    CVector m_200;                  // +0x200 cleared, not used here
    C3dAnimModelRes* m_model;       // +0x20C the model of the current action
    CRmaRes* m_rma;                 // +0x210 the action table
    int     m_flashMode;            // +0x214 1 or 2: flash every other frame
    int     m_flashOn;              // +0x218 the flash phase
    int     m_flashAlpha;           // +0x21C alpha of the flash frames, 0xFF = opaque
    int     m_fade;                 // +0x220 fade alpha, 0xFF = opaque
    int     m_fadeStep;             // +0x224 fade per frame while dying
    BYTE    m_228;                  // +0x228 a one-shot hit latch (HwangChung3d ENEMY_RUSH2)
};

// A flying 3D monster.
class CBattleFlyingEnemy3d : public CBattleEnemy3d
{
public:
    CBattleFlyingEnemy3d();
    virtual ~CBattleFlyingEnemy3d();
    virtual bool Update();                                      // 4
    virtual int  StateStep(int state);                          // 7
};

// A 3D monster on the ground.
class CBattleGroundEnemy3d : public CBattleEnemy3d
{
public:
    CBattleGroundEnemy3d();
    virtual ~CBattleGroundEnemy3d();
    virtual bool Update();                                      // 4
    virtual int  StateStep(int state);                          // 7
};

#endif // ARC_BATTLEENEMY_H
