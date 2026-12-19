// ParticleMaker.h - CParticleMaker, the map-placed particle emitter
// (factory name `particle`).

#ifndef ARC_PARTICLEMAKER_H
#define ARC_PARTICLEMAKER_H

#include "ArcturusActor.h"

class CParticleMaker : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CParticleMaker)   // registrar 00E02C20
public:
    CParticleMaker();               // 0046D9A2
    virtual ~CParticleMaker();      // 0046D9F2

    virtual bool Update();                      // slot 4, 0046DA0E
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5, 0046F3EE
    virtual void Draw(CRC* rc, CMatrix* view);  // slot 6, 0046F0FF

    int         m_once;             // +0x128 message 9: run one tick, then switch off
    int         m_type;             // +0x12C emitter type 0 .. 16, 30, 31 (not initialised)
    int         m_count;            // +0x130 script counter (messages 44 / 45)
    int         m_max;              // +0x134 types 5 .. 9 and 14 emit only while m_count < m_max (20)
};

#endif // ARC_PARTICLEMAKER_H
