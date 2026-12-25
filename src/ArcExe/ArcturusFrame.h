// ArcturusFrame.h - CArcturusFrame, the main game frame (field, battle
// and cutscenes).
//
// The code is in arcturus_frame.cpp. Size 0xDE0. The base is C3dFrame
// (+0x00 to +0x34); the members follow by offset, starting with the
// state block m_game (+0x34 to +0xF4).

#ifndef ARC_ARCTURUSFRAME_H
#define ARC_ARCTURUSFRAME_H

#include "Frame3d.h"
#include "Math3d.h"
#include "BitmapRes.h"
#include <vector>
#include "ScriptLines.h"
#include "ResMgr.h"
#include "AviPlayer.h"
#include <list>
#include <map>
#include <stack>

class CArcturusContext;
class CView;
class CRC;
class UIDesktop;
class CActor;
class CTexture;
class CArcturusActor;
class CSysexCrowd;
class CArcturus3dActor;
class CTriggerZone;
class CMacroRes;
class CBitmapRes;
class CBattleActor;
class CTokenizer;

// One timed line of a cutscene: the command and the channel whose actor
// runs it. ChangeState(6) files them under frame * 12 + sub-step.
struct CMacroLine
{
    // ChangeState builds each line from a record's text.
    CMacroLine(std::string text, int channel)
        : m_text(text), m_channel(channel) {}
    std::string m_text;     // +0x00
    int         m_channel;  // +0x10
};
typedef std::multimap<int, CMacroLine> CMacroSchedule;

// +0x34 to +0xF4 of CArcturusFrame: the game state (fades, the next map,
// the frame state, the shop and battle arguments). The frame's
// constructor builds this part with the implicit constructor
// (the string +0x48 and the vector +0x58 of the frame) right after the
// C3dFrame base, and its destructor runs last. It is the first
// member (m_game), not a base: the frame destructor passes this + 0x34
// without the null test a base at a non-zero offset gets.
struct CArcturusFrameState
{
    // +0x34: the fade state. The field
    // updates the world in states 0, 3, 10 and 11, only the camera in 1
    // and 2.
    int   m_fade;
    int   m_fadeTime;               // +0x38 frames into the fade
    int   m_fadeColor;              // +0x3C RGB, 0 = black
    BYTE  m_darkFrom;               // +0x40 `darkscreen`: the old level
    BYTE  m_darkTo;                 // +0x41 and the new one
    BYTE  m_pad42[2];
    // +0x44 to +0x60: where the next map change puts the party (`moveto`
    // of a cutscene, the field `warp`).
    float m_warpAngle;              // +0x44 the camera yaw (g_nextCameraAngle)
    std::string m_warpMap;          // +0x48 the map
    CVector m_warp;                 // +0x58 x, y (-1 = on the ground), z
    // +0x64: the current state, +0x68 a requested one (-1 when none);
    // the frame enters the requested state at the start of the next frame.
    int   m_state;
    int   m_nextState;
    // +0x6C: set to 1 when the results screen returns to state 6, the
    // event state.
    int   m_returnToEvent;
    // +0x70: frames since the current state was entered. ChangeState
    // sets it to 0 and the main loop adds 1 every frame.
    int   m_stateTime;
    // The arguments of the field command `callshop N mode [kind]`
    // read by EnterShop.
    int   m_shopNumber;             // +0x74 `#shop N` in shop.txt
    // +0x78: also the page that state 7 opens; 4 = the load screen.
    int   m_callMode;               // +0x78 1 = buy (2 and 3 were removed)
    int   m_shopKind;               // +0x7C the category set, 0 if missing
    // +0x80: the act whose scenarios state 9 offers (1 or 2), set by
    // the field command `callscenarioselect N`.
    int   m_scenarioAct;
    // +0x84: the first argument of the battle set-up, which
    // state 2 passes with the tables and the centre.
    int   m_battleKind;
    float m_centerX;                // +0x88 battle: the battlefield centre
    float m_centerZ;                // +0x8C
    // +0x90: battle: the size of the battlefield; some spells are placed
    // at a fraction of it from the caster (CastMagic).
    float m_fieldSize;
    int   m_battleView;             // +0x94 battle display mode; 2 and 3 also
                                    // draw the enemies' pick boxes (battle_base.cpp)
    // +0x98 to +0xA4: battle, set by Message.
    int   m_phaseStep;              // +0x98 cleared on battle start and by message 10
    int   m_phaseArg;               // +0x9C message 10 stores its argument here
    int   m_keyHeld;                // +0xA0 1 while a button is held; then a member
                                    // whose gauge fills drops its tactic (message 9)
    CBattleActor* m_turnMember;     // +0xA4 the member whose turn it is
    // +0xA8: battle: the acting member; the
    // event commands say/shout/ear/monologue set it to the speaker.
    CBattleActor* m_actingMember;
    // +0xAC: the member whose command menu is open (the
    // menus and the equipment preview read its party slot).
    CBattleActor* m_menuActor;
    // +0xB0 to +0xF4: the target cursor. The target-list builder
    // fills the list; state 2 builds it once and ends the battle at once
    // when it is empty.
    CBattleActor* m_lastTarget;     // +0xB0 the previous target
    CBattleActor* m_target;         // +0xB4
    CBattleActor* m_targets[12];    // +0xB8
    CBattleActor* m_effectActor;    // +0xE8 message 12 spawns its effects on it
    int   m_targetCursor;           // +0xEC
    int   m_targetCount;            // +0xF0
};

// +0xF4 to +0x4A4 of CArcturusFrame: fixed tables of script values,
// built by the implicit constructor and destroyed with the frame.
// Which script features own each array has not been traced.
//
// It is the battle set: Message 0 (battle start) reads the
// set's lines from the world script. Fields at +0x19C /
// +0x1FC are not written there.
struct CArcturusScriptTables
{
    int         m_battleType;       // +0x00 `battletype N`, -1 = not given
    int         m_typeArg1;         // +0x04 its 2nd and 3rd numbers (types 0 and 2)
    int         m_typeArg2;         // +0x08
    int         m_enemyCount;       // +0x0C `enemy` lines, at most 6
    int         m_randomCount;      // +0x10 `randomenemy` lines (no limit)
    std::string m_enemyName[6];     // +0x14 `enemy name model`
    std::string m_enemyModel[6];    // +0x74
    std::string m_randomEnemy[10];  // +0xD4 `randomenemy name weight`
    int         m_randomWeight[10]; // +0x174
    std::string m_strings19C[6];    // +0x19C
    std::string m_strings1FC[6];    // +0x1FC
    CVector     m_positions[10];    // +0x25C `position x z`, 10 needed for type 1
    int         m_itemCount;        // +0x2D4 `item name [rate]` lines, at most 10
    int         m_itemRate[10];     // +0x2D8 the drop rate, 100 when not given
    std::string m_itemName[10];     // +0x300
    std::vector<std::string> m_neverFleeMsg;    // +0x3A0 `neverfleemsg` lines
};

// One rain drop of `setweather 1`, in
// screen pixels; landY 0 = free.
struct CRainDrop
{
    int x, y, landY, prevX, prevY;
};

// One of the twenty records at +0xBF8. Not traced yet.
struct CArcturusFrameRecord
{
    int         m_00;  // suggested rename: m_x, but changed optimized builds
    int         m_04;  // suggested rename: m_z, but changed optimized builds
    std::string m_text;             // +0x08
};

class CArcturusFrame : public C3dFrame
{
    DECLARE_FACTORY(CArcturusFrame)     // registrar 004A4840

public:
    CArcturusFrame();                   // 0049D52D
    virtual ~CArcturusFrame();          // 0049D7F6

    virtual void Begin();               // slot 3, 0049DA86
    virtual void Run();                 // slot 4, 0049ED2C: the main loop
    virtual void End();                 // slot 5, 0049E155
    virtual void Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c);   // slot 6, 004A2374
    // The field script interpreter. Runs the world's script
    // (CTextRes) from line `line`; `name` is the object the script
    // belongs to, `ifStack` its if/else stack.
    void RunScript(int line, std::string name, CIfStack* ifStack);
    // The second half of the interpreter's command chain;
    // returns 0 when the script stops (a waiting command or the end).
    int RunScriptMore(CTokenizer& tok, int line, std::string& name, CIfStack* ifStack);
    // The battle event interpreter. Runs the
    // battle script from `line`; -1 only stops it.
    void RunBattleEvent(int line, std::stack<int>* ifStack, std::stack<int>* eventStack);
    void AskDisc(int disc);         // 004A40D2: the "insert disc" prompt of playcd

    // The context and the view of the frame (the
    // CFrame members +0x08 and +0x04), typed for the game.
    CArcturusContext* GetWorld();
    CView* GetView();
    // The renderer +0x30; inline, folded with other +0x30 getters.
    CRC* GetRC() { return m_rc; }

    // The state machine. ChangeState runs the
    // enter code of a state at once.
    void ChangeState(int state);    // 0049E296
    // Build the target list.
    // Returns nonzero when the list is not empty.
    int  BuildTargets(int mode);
    // Carry out the AI decision of fighter `index`.
    void RunDecision(int index, int isPlayer);
    // Carry out the command the player picked.
    void DoCommand(int action, int index);
    // The phase handler, camera and input of the battle phase.
    void UpdatePhase();
    // The ground cursor; stores the picked point.
    void GroundCursor(float* x, float* z);
    // The target cursor; nonzero while the mouse is over
    // something.
    int  TargetCursor();
    // The battle HUD.
    void DrawBattleHud();
    // The party portraits.
    void DrawBattleFaces();
    void UpdateBattle();            // 00546C27: the frame function (battle-hud.md)

    // Parts of every state's frame function.
    int  ConfirmQuit();             // 004A428F: the Escape dialog, IDYES = 6
    void UpdateEffects();           // 0049FEF2: the screen effects
    // The message window, the `header` caption, the compass,
    // the `choose` window and the debug overlay.
    void DrawCompass();
    void DrawTimeAttack();          // 004A3E62: fades and the time-attack clock
    void CheckScreenshot();         // 004A3D76: the screenshot key

    // State 8, the overview camera (F5).
    void UpdateOverview();          // 005A58B0: the frame function
    void EnterOverview();           // 005A5BCD: the enter code
    void LeaveOverview();           // 005A5D05: start the way back

    // State 1, the in-game menu.
    void UpdateMenu();              // 00588B40: the frame function
    void EnterMenu();               // 00589052: the enter code

    // State 4, the shop.
    void UpdateShop();              // 005F2370: the frame function
    void EnterShop();               // 005F271F: the enter code

    // State 7, the system screen (item box, party, save, load).
    void UpdateSystemScreen();      // 00580E50: the frame function
    void EnterSystemScreen();       // 005811E6: the enter code

    // State 9, the scenario select screen.
    void EnterScenarioSelect();     // 005815C9: the enter code
    void UpdateScenarioSelect();    // 00581613: the frame function

    // State 10, game over.
    void UpdateGameOver();          // 00580580: the frame function
    void EnterGameOver();           // 00580B4A: the enter code

    // State 3, the battle results screen.
    void SnapshotResults();         // 005616F0: darken and save the last frame
    void UpdateResults();           // 005620AD: the frame function

    // Take the snapshot (map, position, facing, play time)
    // that the next save will store and that "to the last place" on
    // the game-over screen warps back to.
    void TakeSnapshot();

    // State 0, the field (field_frame.cpp).
    void UpdateField();             // 005AD57C: the frame function
    void UpdateCursorMode();        // 005AC890: pick the mouse cursor
    void UpdateChoice();            // 005ACD43: the `choose` menu

    // Parts of the field frame that live in arcturus_frame.cpp.
    void UpdateUnused();            // 0049E76A: state 5's frame function, empty (main-game-dispatcher.md)
    void UpdateFade();              // 0049E775: fades and the scene end (rsa-commands.md)
    void UpdateMessage();           // 0049F641: the message window text (book-text.md)
    void UpdateBattleMessage();     // 0049FB24: the same for battle events (battle-events.md)
    void TickCaption();             // 004A01B0: caption countdown
    int  IsScreenBusy();            // 004A01DC: effect mode or a crowd timer running
    // The screen effects over the scene: the white flash, the
    // villain name card, the `memo` shutters, the five captions, the six
    // fixed crowd texts and the speech balloons.
    void DrawCaptions();
    // The text of the six fixed crowd slots and of the speech
    // balloons, over the plates DrawCaptions drew.
    void DrawCrowdText();
    // The texts over the windows DrawCompass drew: the name of
    // the compass point, the `header` caption, the item message and its
    // icon, the portrait, the message lines and the `choose` rows (the
    // highlighted row red).
    void DrawBattleCaption();
    void UpdateWeather();           // 004A36E3: rain and snow (rsa-commands.md)
    void DrawWeather(CRC* rc);      // 004A3B4E: the rain lines
    void SetWeather(int mode);      // 004A3CC0: `setweather` word 1
    void DrawActionMode();          // 004A3D8C: the action-mode indicator

    // State 6, the RSA cutscene (macro_frame.cpp).
    void StartMacro(int tick);      // 0059E8C0: jump to tick `tick`
    void UpdateMacro();             // 0059EA8F: the frame function
    // The message window's closing step (`close`).
    void CloseMessage();
    // Scroll the window up one line; typing goes on in line 3.
    void ScrollMessage();
    void ReflowMessage(bool battle);
    // Add a byte, or a two-byte character, to the
    // current line. Another adds the character to the line before it,
    // for a character that must not start a line (kinsoku).
    void AddChar(int c);
    void AddChar(int lead, int trail);
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA)
    void AddCharToPrevLine(int lead, int trail);
#endif
    // The commands shared with the field script (variables,
    // items, music, fades); `line` is -1 from a cutscene. Returns 0
    // when the script has to stop.
    int RunSystemCommand(CTokenizer& tok, int line);
    // Inline, folded with the same inline of other
    // classes: the value of a world-script key ("" when missing).
    std::string GetWorldValue(std::string key) { return GetResMgr()->GetValue(key); }
    // Inline: whether the world script sets `key`.
    bool HasWorldValue(std::string key) { return GetResMgr()->HasWorldKey(key); }
    // Inline: atoi of the world-script value of `key`.
    int GetWorldInt(std::string key) { return atoi(GetResMgr()->GetValue(key).c_str()); }

    CArcturusFrameState m_game;     // +0x34 to +0xF4
    CArcturusScriptTables m_tables; // +0xF4 to +0x4A4
    // +0x4A4: `btlmusic N`: -1 (not given) plays track 8, 0 keeps the
    // field music.
    int   m_battleMusic;
    // +0x4A8 / +0x4AC: the field music (group and track), saved when a
    // battle starts and played again by the results screen;
    // -1 when none.
    int   m_fieldMusicGroup = -1;
    int   m_fieldMusicTrack = -1;
    // +0x4B0 / +0x4B4: the battle event script.
    int   m_eventRunning = 0;           // +0x4B0 1 while the script runs
    int   m_noEvent;                // +0x4B4 1 = no event block is active
    bool  m_groundCursor;           // +0x4B8 battle: show the tile cursor
    BYTE  m_pad4B9[3];
    int   m_cursorX;                // +0x4BC the .gat cell under the
    int   m_cursorZ;                // +0x4C0 ground cursor (00543CB9)
    // +0x4C4 to +0x518: battle, set by Message. The m_4xx ones are not
    // traced yet.
    int   m_4C4 = 0;                    // +0x4C4 message 2
    int   m_4C8;  // suggested rename: m_cursorOffX, but changed optimized builds
    int   m_4CC = 0;  // suggested rename: m_cursorOffZ, but changed optimized builds
    int   m_4D0;                    // +0x4D0 to +0x4D8 message 4
    int   m_4D4 = 0;
    int   m_4D8;
    int   m_4DC = 0;                    // +0x4DC / +0x4E0 message 13: first / second
    int   m_4E0;                    // slot in use, +0x4E4 / +0x4E8 their timers
    int   m_4E4 = 0;
    int   m_4E8;
    int   m_4EC = 0;                    // +0x4EC / +0x4F0 message 13 arguments
    int   m_4F0;
    int   m_4F4 = 0;                    // +0x4F4 message 13 colour (ARGB)
    int   m_4F8;                    // +0x4F8 to +0x500 message 14
    int   m_4FC = 0;
    int   m_500;
    int   m_comboHits = 0;              // +0x504 message 5 adds one
    int   m_comboShown;             // +0x508 counts up towards it
    int   m_comboTimer = 0;             // +0x50C display timer
    int   m_action;                 // +0x510 the picked command (combat-phase-system.md)
    int   m_targetKind = 0;             // +0x514
    int   m_actionId;               // +0x518 the item, spell or skill id
    // +0x51C: the state before the current one (ChangeState keeps it).
    // State 7 returns to it.
    int   m_prevState;
    // +0x520 to +0x988: the field.
    int   m_compassOn;              // +0x520 the compass widget is shown
    // +0x524 to +0x590: the battle event script.
    int   m_eventStart = 0;             // +0x524 the line the script starts at
    int   m_eventResume;            // +0x528 the line after a wait, or -1
    int   m_52C = 0;                    // +0x52C cleared on battle start
    // +0x530: the if/elseif branch stack, +0x560: the event stack, both
    // std::stack<int> (0x30 bytes each); passed to RunBattleEvent.
    std::stack<int> m_ifStack;      // +0x530
    std::stack<int> m_eventStack;   // +0x560
    // +0x590 to +0x5B4: the running cutscene (state 6).
    CMacroRes* m_macro;             // +0x590
    int   m_macroTick;              // +0x594 the current tick
    int   m_macroState;             // +0x598 0 run, 1 the message window, 2 a key
    int   m_macroWait;              // +0x59C cleared by `wait`, never read here
    CMacroSchedule m_schedule;      // +0x5A0 tick -> line
    CMacroSchedule::iterator m_scheduleIt;  // +0x5B0 the next line
    int   m_startTick;              // +0x5B4 StartMacro's tick; skip to it
    CAviPlayer m_avi;               // +0x5B8 the `movie` command's player
    int   m_moviePlaying;           // +0x79C
    // +0x7A0: the mouse cursor: 0 arrow, 1 actor, 2 model, 3 walk,
    // 4 ground, 5 turning, 6 message, 7 menu (the action number in
    // system\cursors.act).
    int   m_cursorMode = 0;
    CActor* m_cursorActor;          // +0x7A4 the actor under the cursor
    CActor* m_cursorModel;          // +0x7A8 the model under the cursor
    CBitmapRes* m_7AC;          // +0x7AC the `dispbmp` picture; cleared by StartMacro; suggested rename: m_dispBmp, but changed optimized builds
    // +0x7B0: a full-screen picture in 4 parts ([0] to [3]), or in one
    // part ([4], drawn as part 4). Begin clears all five in one loop.
    CTexture* m_pictures[5];
#ifdef ARC_FAMILY_2001
    // The 2001 family has one more 4-byte member here, which the DVD
    // dropped. operator new asks for 0xDE4 bytes against the DVD's 0xDE0,
    // and every member from m_7C4 on sits 4 bytes later. No code reads
    // or writes the slot.
    int   m_jewel7C4;
#endif
    int   m_7C4;           // +0x7C4 cleared by StartMacro; suggested rename: m_dispBmpTimer, but changed optimized builds
    int   m_dispBmpOn;              // +0x7C8 draw g_dispBmp instead of the field
    std::string m_choiceText[10];   // +0x7CC the `choose` rows
    std::string m_speakerName;      // +0x86C the object whose script talks
    int   m_choiceCount;            // +0x87C 0 = no `choose` menu open
    int   m_choice;                 // +0x880 the highlighted row
    int   m_choiceLine;             // +0x884 file * 10000 + line of `choose`
    int   m_choiceWidth;            // +0x888 pixels
    int   m_choiceLeft;             // +0x88C
    int   m_choiceTop;              // +0x890
    std::string m_portrait;         // +0x894 the face picture, empty for none
    int   m_messageStyle;           // +0x8A4 0 say, 1 shout, 2 monologue and ear
    std::string m_messageLines[5];  // +0x8A8 the five lines of the window
    int   m_messageLine;            // +0x8F8
    int   m_messageChar = 0;            // +0x8FC cleared when a message starts
    std::string m_messageText;      // +0x900 the whole text of the message
    std::string m_messageFlow;      // shown text of this window, '\0' between finished says
    int   m_messageLayoutWidth = 0;
    int   m_messageLayoutHeight = 0;
    bool  m_messageOverflowRepeat = false;
    int   m_messageState;           // +0x910 0 closed, 5 and 7 wait for a key
    int   m_messageTimer;           // +0x914
    int   m_messageFast;            // +0x918 type the rest at once (a key, or a shout)
    CArcturusActor*   m_speaker;      // +0x91C the speaker: an actor,
    CArcturus3dActor* m_speakerModel; // +0x920 a model
    CTriggerZone*     m_speakerZone;  // +0x924 or a zone
    CBattleActor* m_eventActor;     // +0x928 the actor a battle event wants in view
    int   m_turning = 0;                // +0x92C the right button turns the camera
    int   m_compassAngle;           // +0x930 the map's `news` angle, degrees
    int   m_playLock;               // +0x934 a script is running
    CIfStack m_mapIfStack;      // +0x938 the map script's if stack (0x30 bytes)
    int   m_menuAllowed;            // +0x968 F2 and the right button open the menu
    // +0x96C: the `header` caption of a cutscene.
    std::string m_headerText;       // +0x96C
    int   m_headerTimer;            // +0x97C ticks left
    int   m_980;                // +0x980 set to -1 when a message closes; suggested rename: m_gotItem, but changed optimized builds
                                    // `getitem` keeps the item id here
    int   m_headerFlag;             // +0x984 1 when `header` has a third word
    std::string m_message;          // +0x988 the text still to show
    // +0x998 to +0xA80: the battle screen effect ("quake").
    int   m_fxCounter;              // +0x998 frames since the effect began
    int   m_fxMode = 0;                 // +0x99C 1 flash, 2 fade, 4 quake
    BYTE  m_pad9A0[4];
    // +0x9A4: `sysex vilname`, the villain name card (two lines, the
    // style, and the frames it stays).
    std::string m_vilName[2];       // +0x9A4 the two lines
    int   m_vilStyle;               // +0x9C4
    int   m_vilTime = 0;                // +0x9C8 150 for style 1, else 300
    int   m_headerFlick;            // +0x9CC `sysex headerflick`
    // +0x9D0 to +0xA00: `setweather`.
    int   m_weather = 0;                // +0x9D0 0 off, 1 rain, 2 snow
    std::list<CRainDrop> m_rain;    // +0x9D4 the drops
    int   m_rainSpeed;              // +0x9E0
    float m_rainTilt = 0.0f;               // +0x9E4 degrees
    float m_rainWind;               // +0x9E8 degrees
    int   m_snowAtCamera = 0;           // +0x9EC always 0
    int   m_snowFlakes;             // +0x9F0 per frame
    int   m_snowFall = 0;               // +0x9F4
    int   m_snowA;                  // +0x9F8 never read
    int   m_snowB = 0;                  // +0x9FC never read
    // +0xA00: the five `sysex header` caption slots.
    int   m_capOn[5];               // +0xA00
    int   m_capTime[5];             // +0xA14 frames left
    std::string m_capText[5];       // +0xA28
    int   m_quakeTime;              // +0xA78 frames, -1 = endless
    int   m_quakeAxis = 0;              // +0xA7C 0 x, 1 y, 2 z
    float m_quakeScale;             // +0xA80
    CVector m_quakeOffset;          // +0xA84 not traced yet
    int   m_memo;                   // +0xA90 `sysex memo`
    // +0xA94: the six fixed `sysex crowd` text slots.
    int   m_crowdTime[6];           // +0xA94 frames left
    int   m_crowdType[6];           // +0xAAC the frame style of the plate
    std::string m_crowdText[6];     // +0xAC4
    // +0xB24: the live speech balloons.
    std::list<CSysexCrowd*> m_crowds;
    float m_savedYaw;               // +0xB30 the camera before the overview
    float m_savedDistance = 0.0f;          // +0xB34
    float m_savedPitch;             // +0xB38
    float m_savedDistanceStep = 0.0f;      // +0xB3C
    // +0xB40: -1 while the overview is shown; set to 0 by LeaveOverview,
    // then counts the frames of the way back.
    float m_overviewTime;
    // +0xB44 to +0xB50: cleared by EnterMenu and EnterShop; their use is
    // not traced yet.
    int   m_uiB44 = 0;
    int   m_uiB48;
    int   m_uiB4C = 0;
    int   m_uiB50;
    UIDesktop* m_desktop;           // +0xB54 the menu or shop screen
    CBitmapRes m_bitmapB58;         // +0xB58 not traced yet
    CBitmapRes m_bitmapB80;         // +0xB80
    CBitmapRes m_bitmapBA8;         // +0xBA8
    CBitmapRes m_bitmapBD0;         // +0xBD0
    CArcturusFrameRecord m_records[20]; // +0xBF8; suggested rename: m_compassPoints, but changed optimized builds
    int   m_compassCount;           // +0xDD8 points on the compass
    int   m_compassChoice;          // +0xDDC the marked point, -1 none
};

// The running game frame.
extern CArcturusFrame* g_gameFrame;     // 006BA690
// Set to the frame by Begin.
// Whether the two-byte Shift-JIS character must not start a
// line (closing punctuation, small kana).
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA)
int __fastcall IsKinsoku(int lead, int trail);
#endif

// One pick rectangle of the list below, 0x1C bytes.
struct CPickRect
{
    int     x0;                     // +0x00 the smaller of the two x
    int     x1;                     // +0x04 the larger
    int     y0;                     // +0x08
    int     y1;                     // +0x0C
    int     kind;                   // +0x10 1 player, 2 actor, 3 model, 5 battle actor
    CActor* object;                 // +0x14
    CActor* model;                  // +0x18
};

// The screen rectangles that mouse clicks are tested against,
// a list of heap records. The constructor and push_back are
// the std::list templates.
class CPickList : public std::list<CPickRect*>
{
public:
    ~CPickList();                   // 004A455E
    void Clear();                   // 004A45A6: delete every record
    // What is under (x, y): 0 nothing, 1 the ground, 2 an actor, 3 a
    // model; the actor and model are returned through the pointers.
    int  HitTest(int x, int y, CActor** actor, CActor** model); // 004A463E
    // Add a rectangle (x0, x1, y0, y1) of kind `kind` that stands for
    // `object` (kind 5 is a 3D battle enemy).
    void Add(int x0, int x1, int y0, int y1, int kind, CActor* object);   // 004A46E2
    // The same with the actor in the model field.
    void AddModel(int x0, int x1, int y0, int y1, int kind, CActor* model);
};
extern CPickList g_pickList;

// The name of the trigger zone whose label is running,
// defined with the field interpreter.
extern std::string g_zone;

// The leader's screen point that the walk cursor turns around.
extern int g_leaderScreenX;
extern int g_leaderScreenY;

#endif // ARC_ARCTURUSFRAME_H
