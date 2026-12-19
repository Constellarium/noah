// BattlePlayer.h - the twelve character classes.
//
// Each class replaces only slots 5 (Message),
// 7 (StateStep) and 15 (ChangeState) of CBattlePlayer (BattleActor.h);
// the Act 2 classes (Sizz2, Maria2, Elluard2) derive from the Act 1 ones.

#ifndef ARC_BATTLEPLAYER_H
#define ARC_BATTLEPLAYER_H

#include "BattleActor.h"
#include "Object.h"

class CBattleSizz : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleSizz)
public:
    CBattleSizz();                                          // 0054E20B
    virtual ~CBattleSizz();                                 // 0054E244
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 0054E8F4
    virtual int  StateStep(int state);                      // 7: 0054E542
    virtual void ChangeState(int state);                    // 15: 0054E260

    int          m_1F8;             // +0x1F8 cleared by the constructor and by a spell command
};

class CBattleSizz2 : public CBattleSizz
{
    DECLARE_FACTORY_NAMED(CBattleSizz2)
public:
    CBattleSizz2();                                         // 0054D53F
    virtual ~CBattleSizz2();                                // 0054D56B
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 0054E08B
    virtual int  StateStep(int state);                      // 7: 0054DA99
    virtual void ChangeState(int state);                    // 15: 0054D587
};

class CBattleMaria : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleMaria)
public:
    CBattleMaria();                                         // 0055022E
    virtual ~CBattleMaria();                                // 0055025A
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 005516DA
    virtual int  StateStep(int state);                      // 7: 0055075F
    virtual void ChangeState(int state);                    // 15: 00550276
};

// Act 2 Maria. Its three slots
// call CBattlePlayer's versions directly, not Maria's.
class CBattleMaria2 : public CBattleMaria
{
    DECLARE_FACTORY_NAMED(CBattleMaria2)
public:
    CBattleMaria2();                                        // 0054EA50
    virtual ~CBattleMaria2();                               // 0054EA7C
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 005500DF
    virtual int  StateStep(int state);                      // 7: 0054EFA1
    virtual void ChangeState(int state);                    // 15: 0054EA98
};

class CBattleElluard : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleElluard)
public:
    CBattleElluard();                                       // 005530C3
    virtual ~CBattleElluard();                              // 005530EF
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 00554841
    virtual int  StateStep(int state);                      // 7: 0055367F
    virtual void ChangeState(int state);                    // 15: 0055310B
};

// Act 2 Elluard. Its three
// slots call CBattlePlayer's versions directly, not Elluard's.
class CBattleElluard2 : public CBattleElluard
{
    DECLARE_FACTORY_NAMED(CBattleElluard2)
public:
    CBattleElluard2();                                      // 00551829
    virtual ~CBattleElluard2();                             // 00551855
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 00552F74
    virtual int  StateStep(int state);                      // 7: 00551DB2
    virtual void ChangeState(int state);                    // 15: 00551871
};

// Ai. Her full-gauge attack depends on
// the name of the equipped weapon.
class CBattleAi : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleAi)
public:
    CBattleAi();                                            // 00554990
    virtual ~CBattleAi();                                   // 005549C9
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 005559B1
    virtual int  StateStep(int state);                      // 7: 00554D16
    virtual void ChangeState(int state);                    // 15: 005549E5

    int          m_1F8;             // +0x1F8 cleared by the constructor, never read here
};

class CBattleTenzi : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleTenzi)
public:
    CBattleTenzi();                                         // 00555B24
    virtual ~CBattleTenzi();                                // 00555B50
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 00557B38
    virtual int  StateStep(int state);                      // 7: 005565F0
    virtual void ChangeState(int state);                    // 15: 00555B6C
};

class CBattleCeline : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleCeline)
public:
    CBattleCeline();                                        // 00557C87
    virtual ~CBattleCeline();                               // 00557CB3
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 00558FF1
    virtual int  StateStep(int state);                      // 7: 005581A3
    virtual void ChangeState(int state);                    // 15: 00557CCF

    int m_1F8;      // +0x1F8 never read or written by this class's code
};

class CBattleCarrot : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleCarrot)
public:
    CBattleCarrot();                                   // 00559140
    virtual ~CBattleCarrot();                           // 0055916C
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 0055A6D5
    virtual int  StateStep(int state);                      // 7: 00559690
    virtual void ChangeState(int state);                    // 15: 00559188
};

class CBattlePeach : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattlePeach)
public:
    CBattlePeach();                                    // 0055A824
    virtual ~CBattlePeach();                            // 0055A850
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 0055BC22
    virtual int  StateStep(int state);                      // 7: 0055AD3D
    virtual void ChangeState(int state);                    // 15: 0055A86C
};

class CBattleKreutzer : public CBattlePlayer
{
    DECLARE_FACTORY_NAMED(CBattleKreutzer)
public:
    CBattleKreutzer();                                 // 0055BD71
    virtual ~CBattleKreutzer();                         // 0055BD9D
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // 5: 0055DC56
    virtual int  StateStep(int state);                      // 7: 0055C425
    virtual void ChangeState(int state);                    // 15: 0055BDB9
};

#endif // ARC_BATTLEPLAYER_H
