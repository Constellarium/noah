#ifndef NOAH_COMPAT_DINPUT_H
#define NOAH_COMPAT_DINPUT_H
#include "windows.h"

struct IDirectInputA;
struct IDirectInputDeviceA;
typedef IDirectInputA* LPDIRECTINPUT;
typedef IDirectInputDeviceA* LPDIRECTINPUTDEVICE;
#define DI_OK S_OK
#endif
