#ifndef NOAH_ACTIONS_H
#define NOAH_ACTIONS_H

// Game actions. 0-9 are the existing logical buttons.
enum
{
    ACTION_UP = 0,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_DOWN,
    ACTION_ACTION0,
    ACTION_ACTION1,
    ACTION_TURN_CCW,
    ACTION_TURN_CW,
    ACTION_ZOOM_OUT,
    ACTION_ZOOM_IN,
    ACTION_CANCEL,
    ACTION_GAME_MODE,
    ACTION_DIARY,
    ACTION_COMPASS_NEXT,
    ACTION_COMPASS_PREV,
    ACTION_OVERVIEW,
    ACTION_HISTORY,
    ACTION_SCREENSHOT,
    ACTION_SETTINGS,
    ACTION_RUN,
    ACTION_BATTLE_ATTACK,
    ACTION_BATTLE_DEFENSE,
    ACTION_BATTLE_SKILL,
    ACTION_BATTLE_ITEM,
    ACTION_BATTLE_EQUIP,
    ACTION_BATTLE_AUTO,
    ACTION_BATTLE_MOVE,
    ACTION_BATTLE_FLEE,
    ACTION_CONFIRM,
    ACTION_LEAVE_TARGET,
    ACTION_BATTLE_TACTIC1,
    ACTION_BATTLE_TACTIC2,
    ACTION_BATTLE_TACTIC3,
    ACTION_BATTLE_TACTIC4,
    ACTION_BATTLE_TACTIC5,
    ACTION_COUNT
};

int ActionKey(int action);
void BindAction(int action, int vk);
int IsActionDown(int action);
bool ActionMatchesScancode(int action, int scancode);
int BattleHotkeyAction(int vk);
void RefreshPads();
int IsPadActionDown(int action);
void ApplyPadMouse();
int PadMouseLeft();
int PadMouseRight();
int PadCursorHidden();
int PadCursorVirtual();
void PadCursorPosition(int* x, int* y);
void NoteOsPointer(int x, int y, int buttons);
float PadRightX();
float PadRightY();
bool PadShoulderLeft();
bool PadShoulderRight();
bool PadTriggerOut();
bool PadTriggerIn();
int PadAnalogMove(float* x, float* y);

int PadLayoutOfConnected(int index, int* layout);
int PadConnectedCount();
bool PadLayoutHasButton(int layout, int button);
bool PadClassicAttached();
bool PadLayoutButtonDown(int layout, int button);

#endif
