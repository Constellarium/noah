#ifndef NOAH_COMPAT_MMSYSTEM_H
#define NOAH_COMPAT_MMSYSTEM_H
#include "windows.h"

typedef UINT MMRESULT;
typedef DWORD FOURCC;
#define MMSYSERR_NOERROR 0

struct WAVEFORMATEX {
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
};
typedef WAVEFORMATEX* LPWAVEFORMATEX;
#define WAVE_FORMAT_PCM 1

typedef void* HMIXER;
typedef void* HMIXEROBJ;
struct JOYINFOEX {
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwXpos;
    DWORD dwYpos;
    DWORD dwZpos;
    DWORD dwRpos;
    DWORD dwUpos;
    DWORD dwVpos;
    DWORD dwButtons;
    DWORD dwButtonNumber;
    DWORD dwPOV;
    DWORD dwReserved1;
    DWORD dwReserved2;
};
#ifndef mmioFOURCC
#define mmioFOURCC(ch0, ch1, ch2, ch3)     ((DWORD)(BYTE)(ch0) | ((DWORD)(BYTE)(ch1) << 8) |      ((DWORD)(BYTE)(ch2) << 16) | ((DWORD)(BYTE)(ch3) << 24))
#endif


struct MIXERCONTROL {
    DWORD cbStruct;
    DWORD dwControlID;
    DWORD dwControlType;
    DWORD fdwControl;
    DWORD cMultipleItems;
    char szShortName[16];
    char szName[64];
    union {
        struct { LONG lMinimum; LONG lMaximum; };
        struct { DWORD dwMinimum; DWORD dwMaximum; };
        DWORD dwReserved[6];
    } Bounds;
    union {
        DWORD cSteps;
        DWORD cbCustomData;
        DWORD dwReserved[6];
    } Metrics;
};

#endif
