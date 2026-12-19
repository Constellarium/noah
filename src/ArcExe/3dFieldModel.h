// 3dFieldModel.h - C3dFieldModel, C3dFieldEnemy and CMacroActor3d, the
// actors that show an animated .rsx model.
//
// CMacroActor3d is a copy of the C3dFieldModel code on top of
// CMacroActor, with the members in a slightly different order.

#ifndef ARC_3DFIELDMODEL_H
#define ARC_3DFIELDMODEL_H

#include "ArcturusActor.h"
#include "MacroActor.h"

class C3dAnimModelRes;

// One entry of the action map: the first and last frame of an action.
// No constructor, so std::map::operator[] gives a new entry whatever is
// on the stack (bug).
struct CFrameRange
{
    int first;
    int second;
};

typedef std::map<int, CFrameRange> CActionMap;

// The macro copy has its own entry type: its map code is a separate
// instantiation from the field model's.
struct CMacroFrameRange
{
    int first;
    int second;
};

typedef std::map<int, CMacroFrameRange> CMacroActionMap;

class C3dFieldModel : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(C3dFieldModel)    // registrar 00E03858
public:
    C3dFieldModel();                        // 00474378
    virtual ~C3dFieldModel();               // 004744F3

    virtual bool Update();                  // slot 4, 00474BBF
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
                                            // Slot 5
    virtual void Draw(CRC* rc, CMatrix* view);  // slot 6, 0047458C
    virtual int  StateStep(int state);      // slot 7, 004751D8
    virtual void Animate();                 // slot 8, 00474D52

    void RotateStep();                      // 00474E4D

    int      m_modelFrame;      // +0x128 frame of the model animation
    int      m_repeat;          // +0x12C 0: play once and hold
    int      m_rotateForever;   // +0x130
    int      m_playing;         // +0x134
    CVector  m_accel;           // +0x138 moveaccel acceleration
    CVector  m_target;          // +0x144 moveaccel target point
    CVector  m_targetRot;       // +0x150 moveangle target angles
    CVector  m_rotSpeed;        // +0x15C setanglespeed
    C3dAnimModelRes* m_model;   // +0x168
    CActionMap m_actions;       // +0x16C action id -> frames
    int      m_curAction;       // +0x17C -1 for none
    int      m_actionSpeed;     // +0x180 ticks per frame
    int      m_gravityOn;       // +0x184
    float    m_gravity;         // +0x188 gravityfactor
    float    m_spring;          // +0x18C springfactor
    float    m_friction;        // +0x190 frictionfactor
    int      m_rsxEffect;       // +0x194 0 none, 1 and 2 wobble
    int      m_effectToggle;    // +0x198 flips every drawn frame
    int      m_alphaOpaque;     // +0x19C alphawhenopaque
};

class C3dFieldEnemy : public C3dFieldModel
{
    DECLARE_FACTORY_NAMED(C3dFieldEnemy)
public:
    C3dFieldEnemy();                        // 00475AED
    virtual ~C3dFieldEnemy();               // 00475B19

    virtual bool Update();                  // slot 4, 00475D55
    virtual int  StateStep(int state);      // slot 7, 00475B35
    virtual void Animate();                 // slot 8, 00475E7E

    int      m_idleStart;       // +0x1A0 idle loop (state 0)
    int      m_idleEnd;         // +0x1A4
    int      m_walkStart;       // +0x1A8 walk loop (states 1 and 2)
    int      m_walkEnd;         // +0x1AC
    int      m_touched;         // +0x1B0 set once the battle started
};

class CMacroActor3d : public CMacroActor
{
    DECLARE_FACTORY_NAMED(CMacroActor3d)
public:
    CMacroActor3d();                        // 00475FEF
    virtual ~CMacroActor3d();               // 00476146

    virtual bool Update();                  // slot 4, 004764D1
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);
                                            // Slot 5
    virtual void Draw(CRC* rc, CMatrix* view);  // slot 6, 004761DF
    virtual int  StateStep(int state);      // slot 7, 00476AC6
    virtual void Animate();                 // slot 8, 00476640

    void RotateStep();                      // 0047673B

    // The gravity flag of the copied code is CMacroActor::m_lookMode
    // (+0x138); this class has no member of its own for it.
    int      m_modelFrame;      // +0x14C
    int      m_repeat;          // +0x150
    int      m_playing;         // +0x154
    int      m_rotateForever;   // +0x158
    CVector  m_accel;           // +0x15C
    CVector  m_target;          // +0x168
    CVector  m_targetRot;       // +0x174
    CVector  m_rotSpeed;        // +0x180
    C3dAnimModelRes* m_model;   // +0x18C
    CMacroActionMap m_actions;  // +0x190
    int      m_curAction;       // +0x1A0
    int      m_actionSpeed;     // +0x1A4
    float    m_gravity;         // +0x1A8
    float    m_spring;          // +0x1AC
    float    m_friction;        // +0x1B0
    int      m_rsxEffect;       // +0x1B4
    int      m_effectToggle;    // +0x1B8
    int      m_alphaOpaque;     // +0x1BC
};

#endif // ARC_3DFIELDMODEL_H
