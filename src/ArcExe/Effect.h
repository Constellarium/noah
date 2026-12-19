// Effect.h - CArcturusEffect, the logic object behind every numbered
// effect, and CEffectPrimitive, the children that draw it.
//
// CArcturusEffect: 13 slots, 0x6D74 bytes.
// CEffectPrimitive: 13 slots, 0x39B4 bytes.
// Both live in effect.cpp.

#ifndef ARC_EFFECT_H
#define ARC_EFFECT_H

#include "ArcturusActor.h"
#include "ScreenVertex.h"

class CTexture;
class CEffectPrimitive;

// The 0x50-byte scratch record of the arrays at +0x328 and +0x968. The
// implicit constructor builds the two vectors. Lightning keeps
// a bolt's joints in it: the joint, the step to the next one, the step's
// yaw and pitch in degrees and the matching rotation.
struct CEffectPoint
{
    CVector pos;                    // +0x00
    CVector dir;                    // +0x0C
    float   yaw;                    // +0x18
    float   pitch;                  // +0x1C
    CMatrix aim;                    // +0x20
};

// One record of the three parameter tables (0x50 bytes): the sprite or
// texture name, then what Init and the workers read from it.
struct CEffectParam
{
    char  name[0x40];               // +0x00
    int   lifetime;                 // +0x40 frames
    float scale;                    // +0x44
    int   copies;                   // +0x48 copy count of the primitive
    float fade;                     // +0x4C fade-out frames
};

extern char g_itemEffectNames[110][0x18];   // 00666408, ids 0-101
extern CEffectParam g_effectTableA[10];     // 00666E58, ids 2000-2009
extern CEffectParam g_effectTableB[100];    // 00667178, ids 202-301
extern CEffectParam g_effectTableC[100];    // 006690B8, ids 1000-1099

class CArcturusEffect : public CArcturusActor
{
public:
    CArcturusEffect();                              // 00485540
    virtual ~CArcturusEffect();                     // 00485725, slot 0 via 0049BEA0
    virtual bool Update();                          // slot 4, 004934C7
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5, 00493B6F
    // Slot 6 (inline): an effect draws
    // nothing itself.
    virtual void Draw(CRC* rc, CMatrix* view) {}
    virtual void Slot10();                          // slot 10, 004858C7

    void Init(CArcturusActor* owner, int id);       // 00493CC9
    CEffectPrimitive* AddPrimitive(int kind);       // 00493C32
    // the middle of the 90-degree quadrant of `angle`.
    float SnapFacing(int angle);

    // The per-id workers that Update calls.
    void ItemSprite();                              // 004859A8
    void MonsterSprite();                           // 00485B74
    void NamedSpriteB();                            // 00485D85
    void NamedSpriteC();                            // 0048610E
    void Effect0CA();                               // 00486526
    void Effect0CB();                               // 00486D71
    void Effect0CC();                               // 004875E0
    void Effect0CD();                               // 00488050
    void Effect0CE();                               // 00488666
    void Effect0CF();                               // 00488A6F
    void Effect0D0();                               // 00488D5C
    void Effect0D2();                               // 00489287
    void Effect0D3();                               // 00489858
    void Effect0D4();                               // 00489BB7
    void Shake(int axis);                           // 00489F07
    void Aura();                                    // 0048A001
    void Effect0DA();                               // 0048A99D
    void Effect3F7();                               // 0048AB50
    void Effect3FA();                               // 0048ACDE
    void Explosion();                               // 0048AFBD
    void Effect0DF();                               // 0048B1FA
    void Comet();                                   // 0048B5E2
    void Effect0E2();                               // 0048B6DB
    void Fire();                                    // 0048B7D2
    void Effect0E7();                               // 0048BD42
    void Effect0E8();                               // 0048C169
    void Effect0E9();                               // 0048C5B5
    void Effect0EF();                               // 0048C95D
    void Effect0F2();                               // 0048CC0F
    void Effect0F3();                               // 0048CF3A
    void Effect0F4();                               // 0048D271
    void Effect0F5();                               // 0048D5FA
    void Effect0F6();                               // 0048D950
    void Effect0F7();                               // 0048DCAB
    void Effect0F8();                               // 0048E006
    void Effect0FA();                               // 0048E5E0
    void Snow();                                    // 0048E7FF
    void Effect0FC();                               // 0048E9D9
    void Effect0FD();                               // 0048EC5C
    void Effect0FE();                               // 0048EE96
    void Effect0FF();                               // 0048F0D0
    void Cross();                                   // 0048F54F
    void Effect101();                               // 0048F7E7
    void Lightning();                               // 0048FC63
    void WindCut();                                 // 00490113
    void Effect108();                               // 00490469
    void Effect10A();                               // 00491072
    void SnowBall();                                // 00491391
    void Effect10D();                               // 00491571
    void Effect10E();                               // 0049178D
    void Effect3E8();                               // 00491B81
    void Effect3E9();                               // 00491DD4
    void Effect3EA();                               // 00491F83
    void Effect3F1();                               // 00492132
    void HitFlash();                                // 0049236E
    void Effect3F9();                               // 004926C1
    void Effect3F4();                               // 0049287B
    void Effect3F2();                               // 00492B8C
    void Effect3FF();                               // 00492CC2
    void ShieldFlash();                             // 00492FF1
    void Effect401();                               // 0049326B

    float   m_scale;                // +0x128 1.0 by default
    CVector m_targetPos;            // +0x12C where the effect flies to
    CVector m_relPos;               // +0x138
    CArcturusActor* m_owner;        // +0x144
    bool    m_followFacing;         // +0x148 copy the owner's facing each frame
    int     m_id;                   // +0x14C
    int     m_flags;                // +0x150 bit 0: follow the owner
    CVector m_point;                // +0x154 the point the primitives use
    int     m_marks[10];            // +0x160 per-worker slots, -1 at start
    int     m_shake;                // +0x188 shake amplitude
    int     m_count;                // +0x18C
    int     m_190;                  // +0x190 0x108: bolt step left
    int     m_lifetime;             // +0x194 frames (1000 by default)
    float   m_facing;               // +0x198
    int     m_red;                  // +0x19C tint, 255 by default
    int     m_green;                // +0x1A0
    int     m_blue;                 // +0x1A4
    CVector m_points[16];           // +0x1A8 scratch
    CVector m_points2[16];          // +0x268 scratch
    CEffectPoint m_trail[20];       // +0x328 scratch
    CEffectPoint m_parts[16][20];   // +0x968 scratch (0x108: forks)
    std::list<CEffectPrimitive*> m_prims;  // +0x6D68 the children
};

// One drawn copy of a primitive (0x8C bytes). The constructor
// builds the five vectors.
struct CEffectCopy
{
    CVector pos;                    // +0x00
    CVector corners[4];             // +0x0C
    float   radius;                 // +0x3C
    float   size;                   // +0x40
    float   angle;                  // +0x44
    CMatrix aim;                    // +0x48
    int     alpha;                  // +0x78
    int     red;                    // +0x7C
    int     green;                  // +0x80
    int     blue;                   // +0x84
    DWORD   colour;                 // +0x88 ARGB
};

class CEffectPrimitive : public CArcturusActor
{
public:
    CEffectPrimitive();                             // 00494705
    virtual ~CEffectPrimitive();                    // 00494B1A, slot 0 via 0049C0A0
    virtual bool Update();                          // slot 4, 00497B31
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5, 00497F35
    virtual void Draw(CRC* rc, CMatrix* view);      // slot 6, 00497F80
    virtual void Slot10();                          // slot 10, 00494C04

    void Attach(CArcturusEffect* parent, int kind); // 00497EC7
    void AdvanceFrame();                            // 00494D5C
    void UpdateAlpha();                             // 00494DC7
    void Trail();                                   // 00495008
    void StampCopies();                             // 00497CB5
    void LockTextures();                            // 004980E1
    CScreenVertex Project(CRC* rc, const CMatrix& m, CVector v);  // 0049812A

    // Update per kind.
    void Update0();                                 // 0049538A
    void Update1();                                 // 00495495
    bool Update5();                                 // 004955B9, false once under the ground
    void Update17();                                // 00495990
    void Update6();                                 // 00495B44
    void Update7();                                 // 004964A7
    void Update8();                                 // 0049676D
    bool UpdateStrip();                             // 00496959, kinds 14 and 16; false under the ground
    void Update15();                                // 00496B4B
    void Update9();                                 // 00496E19
    void Update10();                                // 00497209
    void Update11();                                // 00497429
    void Update12();                                // 004975D9
    void Update13();                                // 004979C6
    void Update2();                                 // 00497A3E
    void Update3();                                 // 00497A99

    // Draw per kind.
    void Draw0(CRC* rc, CMatrix* view);             // 004981CC
    void Draw1(CRC* rc, CMatrix* view);             // 00498542
    void Draw2(CRC* rc, CMatrix* view);             // 004988EA
    void Draw3(CRC* rc, CMatrix* view);             // 00498AA2
    void DrawSprite(CRC* rc, CMatrix* view);        // 00498D87, kinds 5-8 and 17
    void DrawQuads(CRC* rc, CMatrix* view);         // 00499501, kinds 9 and 10
    void Draw11(CRC* rc, CMatrix* view);            // 0049987E
    void Draw12(CRC* rc, CMatrix* view);            // 0049A2FF
    void Draw13(CRC* rc, CMatrix* view);            // 0049ABB1
    void DrawStrip(CRC* rc, CMatrix* view);         // 0049B137, kinds 14 and 15
    void Draw16(CRC* rc, CMatrix* view);            // 0049B592

    CArcturusEffect* m_parent;      // +0x128
    CTexture** m_textures;          // +0x12C m_texCount entries
    int     m_130;                  // +0x130
    int     m_pulse;                // +0x134 pulse the alpha
    int     m_kind;                 // +0x138
    int     m_flags;                // +0x13C
    CMatrix m_aim;                  // +0x140 identity at start
    CMatrix m_matrix;               // +0x170 identity at start
    DWORD   m_colour;               // +0x1A0 ARGB
    int     m_red;                  // +0x1A4
    int     m_green;                // +0x1A8
    int     m_blue;                 // +0x1AC
    float   m_alpha;                // +0x1B0 255.0
    float   m_alphaStep;            // +0x1B4
    float   m_fadeRate;             // +0x1B8 1.0
    float   m_alphaMax;             // +0x1BC 255.0
    float   m_alphaMin;             // +0x1C0
    int     m_1C4;                  // +0x1C4
    int     m_lifetime;             // +0x1C8 100
    int     m_frameTicks;           // +0x1CC 4
    int     m_texCount;             // +0x1D0 1
    int     m_1D4;                  // +0x1D4 1
    float   m_segStep;              // +0x1D8 30.0 degrees
    float   m_minRadius;            // +0x1DC
    float   m_radius;               // +0x1E0
    float   m_radiusStep;           // +0x1E4
    float   m_1E8;                  // +0x1E8
    float   m_width;                // +0x1EC
    float   m_widthStep;            // +0x1F0
    float   m_1F4;                  // +0x1F4
    float   m_length;               // +0x1F8
    float   m_lengthStep;           // +0x1FC
    float   m_200;                  // +0x200
    float   m_size;                 // +0x204 1.0
    float   m_sizeStep;             // +0x208
    float   m_20C;                  // +0x20C
    float   m_nearRadius;           // +0x210
    float   m_farRadius;            // +0x214
    float   m_218;                  // +0x218
    float   m_wobble;               // +0x21C
    float   m_220;                  // +0x220
    float   m_wobbleStep;           // +0x224
    float   m_speed;                // +0x228
    float   m_accel;                // +0x22C
    float   m_vspeed;               // +0x230
    float   m_gravity;              // +0x234
    CVector m_offset;               // +0x238
    CVector m_base;                 // +0x244
    CVector m_orbit;                // +0x250
    CVector m_relPos;               // +0x25C
    CVector m_268;                  // +0x268
    CVector m_corners[4];           // +0x274
    float   m_axis[3];              // +0x2A4 the roll axis (no constructor)
    float   m_yaw;                  // +0x2B0
    float   m_pitch;                // +0x2B4
    float   m_roll;                 // +0x2B8
    float   m_yawStep;              // +0x2BC
    float   m_pitchStep;            // +0x2C0
    float   m_rollStep;             // +0x2C4
    float   m_2C8;                  // +0x2C8
    int     m_2CC;                  // +0x2CC
    int     m_marks[10];            // +0x2D0 -1 at start
    int     m_delay;                // +0x2F8 -1 at start
    int     m_fadeStart;            // +0x2FC -1 at start
    CEffectCopy m_copies[100];      // +0x300
    int     m_copyCount;            // +0x39B0 1
};

#endif // ARC_EFFECT_H
