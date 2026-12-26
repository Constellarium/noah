// Input.h - the keyboard test, the mouse and the controller list.
//
// IsKeyDown is an inline function that the linker placed after its first
// user, not with the rest of the input code.

#ifndef ARC_INPUT_H
#define ARC_INPUT_H

#include <windows.h>
#include <vector>

// Non-zero while the key is held (the high byte of GetAsyncKeyState).
//
// HIBYTE comes from the build's windef.h. VC98's casts to WORD first.
// RotP builds against the February 2003 Platform SDK headers, whose
// HIBYTE shifts a DWORD. Same source line in both, different code.
inline int __fastcall IsKeyDown(int vk)
{
    return HIBYTE(GetAsyncKeyState(vk));
}

#include "platform/actions.h"

struct IDirectInputA;
struct IDirectInputDeviceA;
class CController;
struct CInputRecord;

// The DirectInput mouse, 0x30 bytes.
class CMouse
{
public:
    CMouse() { m_device = 0; }                  // 00437F60 (inline)
    void Create();                              // 0043792C: DirectInput mouse
    void Release();                             // 00437AC3
    void Poll();                                // 00437B26
    void Reset();                               // 00437D9B: centre, clear
    int  GetDX() { return m_dx; }               // 00402740 (shared)
    int  GetDY() { return m_dy; }               // 00548FF0 (shared)
    int  GetX() { return m_x; }                 // 00452310 (shared)
    int  GetY() { return m_y; }                 // 004A50C0
    int  GetLeftButton() { return m_edge[0]; }  // 004A4F80, edge state
    int  GetRightButton() { return m_edge[1]; } // 00580DF0 (shared)
    int  GetWheel() { return m_wheel; }         // 005759E0 (shared), 0 = no turn

public:
    IDirectInputA*       m_di;                  // +0x00
    IDirectInputDeviceA* m_device;              // +0x04 the system mouse
    HANDLE               m_event;               // +0x08 never waited on
    int  m_dx;                                  // +0x0C last X movement read
    int  m_dy;                                  // +0x10 last Y movement read
    int  m_x;                                   // +0x14 cursor position
    int  m_y;                                   // +0x18
    int  m_wheel;                               // +0x1C wheel movement this frame
    int  m_down[2];                             // +0x20 left, right: 1 = down
    int  m_edge[2];                             // +0x28 left, right edge state
};

extern CMouse g_mouse;                          // 006BA5C0

// Acquire (1) or unacquire (0) the DirectInput mouse.
int __fastcall AcquireMouse(int acquire);

// The list of keypads and joypads, with the input recorder, which is
// dead code.
class CControllerList
{
public:
    CControllerList();                          // 00437497
    ~CControllerList();                         // 004374C0
    void DeleteAll();                           // 0043750B
    void Update();                              // 00437599, once per frame
    // Create the keypad controller and add it to the list. WinMain's
    // RunGame stores the result in g_keyPad.
    CController* AddKeyPad();
    CController* AddJoyPad();                   // 004376D0, no callers
    void StartRecord(const char* name);         // 00437758, no callers
    void LoadRecording(const char* name);       // 004377A6, no callers
    void StopRecord();                          // 00437860, no callers

public:
    int           m_mode;                       // +0x00 0 live, 1 record, 2 play
    int           m_frame;                      // +0x04 current record
    CInputRecord* m_buffer;                     // +0x08
    char          m_name[0x50];                 // +0x0C recording file
    std::vector<CController*> m_list;           // +0x5C
};

extern CControllerList g_pads;           // 006BA5F8

#endif // ARC_INPUT_H
