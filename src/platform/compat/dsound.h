#ifndef NOAH_COMPAT_DSOUND_H
#define NOAH_COMPAT_DSOUND_H
#include "mmsystem.h"

struct IDirectSound;
struct IDirectSoundBuffer;
typedef IDirectSound* LPDIRECTSOUND;
typedef IDirectSoundBuffer* LPDIRECTSOUNDBUFFER;
#define DS_OK S_OK
#endif
