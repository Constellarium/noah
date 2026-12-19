// SoundSource.h - CSoundSource, the map-placed positional sound
// (factory name `sound`).

#ifndef ARC_SOUNDSOURCE_H
#define ARC_SOUNDSOURCE_H

#include "ArcturusActor.h"

class CWave;

class CSoundSource : public CArcturusActor
{
    DECLARE_FACTORY_NAMED(CSoundSource)     // registrar 00E02AE8
public:
    CSoundSource();                 // 0046F61B
    virtual ~CSoundSource();        // 0046F647

    virtual bool Update();                      // slot 4, 0046F663
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);  // slot 5, 0046F770
    virtual void Draw(CRC* rc, CMatrix* view);  // slot 6, 0046F763 (empty)

    CWave*      m_wave;             // +0x128 the sound (message 1 starts it, message 2 stops it); nothing here sets it
    float       m_volume;           // +0x12C passed to CWave::Start (the map loader stores it as a float)
    float       m_radius;           // +0x130 audible within m_radius * 10
    int         m_first;            // +0x134 1 until the first time the focus comes in range
};

#endif // ARC_SOUNDSOURCE_H
