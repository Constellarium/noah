// arcturus_frame.cpp - CArcturusFrame is the main game frame: the field,
// the battles and the RSA cutscenes are its states. This file has
// its constructor, destructor, the four frame slots, the state machine
// and the shared screen helpers; the states themselves are in other
// files (macro_frame.cpp, battle_event.cpp, the field and menu files).

#include "Common.h"
#include "platform/dialogue_history.h"
#include "App.h"
#include "ArcturusFrame.h"
#include "TitleFrame.h"
#include "ArcturusView.h"
#include "3dContext.h"
#include "Actor2d.h"
#include "GameData.h"
#include "Player.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "ResMgr.h"
#include "UI.h"
#include "MacroRes.h"
#include "RC.h"
#include "SceneManager.h"
#include "TextRes.h"
#include "Music.h"
#include "DispBmp.h"
#include "Session.h"
#include "Controller.h"
#include "Input.h"
#include "ArcturusActor.h"
#include "Arcturus3dActor.h"
#include "TriggerZone.h"
#include "UiHud.h"
#include "Effect2d.h"
#include "Setup.h"
#include "Item.h"
#include "BitmapRes.h"
#include "BattleTotals.h"
#include "Tokenizer.h"
#include "platform/settings.h"
#include "BattleActor.h"
#include "BattleUI.h"
#include "MenuTable.h"
#include "ParticleEffect.h"
#include "ActRes.h"
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <io.h>

// E3 2001 is the English demo: the HUD and battle texts that the 2001
// family pushes as Korean literals are English there ("<Vol.Limited>",
// "Moving Point", "Deadly Blow (A)", "Attack (A)", " Intrusion!!").
// Limited Edition and Jewel keep the Korean texts.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif
// <direct.h> is missing from the VC98 install used for the build; its mkdir is declared by hand.
extern "C" int __cdecl mkdir(const char* dirname);

// From window_2.cpp: the ms between the
// last two drawn frames, the frames drawn and the frames skipped.
extern DWORD g_frameDelta;
extern int g_framesDrawn;
extern int g_framesSkipped;
// The globals of the main frame, in .bss (all start at 0). They are
// defined here because the original places them in this file's .bss
// (after g_pickList, before the CArcturusView registrar).
// The sizes of the character arrays are the gaps to the next
// known variable. The original lays them out in exactly
// this order, after the frame object: VC6 puts globals written with an
// initializer (even "= 0") after the others and keeps their definition
// order. AviPlayer.h does
// not include <vfw.h> (local VfW typedefs instead), so this file has no
// dwICValue slot; the original has none here either. Files that need the slot
// (macro_frame, shop_3) include <vfw.h> themselves.
// The debug overlay. Nothing writes it, so it
// is always off. Its text line g_debugText is defined after
// the registrar below.
// The party position kept over a map
// change.
float g_partyZ = 0;
float g_partyY = 0;
float g_partyX = 0;
int  g_debugOverlay = 0;
// The field command `actionmode`.
int g_actionMode = 0;
// The time attack switch, its start
// and end time.
int g_timeAttackOn = 0;
int g_timeAttackStart = 0;
int g_timeAttackEnd = 0;
// The setplayerangle facing and the next camera angle.
float g_arrivalFacing = 0;
float g_nextCameraAngle = 0;
// The last byte typed, and whether the line has just wrapped, so
// a kinsoku character goes on the line before.
int g_lastMessageChar = 0;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
// RotP and China have no wrapped flag: g_compassAlpha follows
// g_lastMessageChar directly.
#else
int g_messageWrapped = 0;
#endif
// The fade of the compass, 0 to 1 in steps of 0.05.
float g_compassAlpha = 0;
// The next screenshot number to try.
int g_screenshotNo = 0;
// The frame of the action-mode indicator and its
// tick counter.
int g_actionModeFrame = 0;
int g_actionModeTick = 0;
// The object name passed with the map's Frame::Init script.
// Nothing writes it, so it is always "".
#if defined(ARC_RELEASE_ROTP)
// RotP keeps these as "" literals at the three sites, one byte each:
// Processor Pack 9044 packs the empty literals of a file one byte apart
// in .bss, where the SP5 compiler gives each its own dword.
#define g_frameInitName ""
#define g_scrollBlank ""
#define g_closeBlank ""
#else
char g_frameInitName[4] = "";
// The same kind of never-written "", used to clear
// the window lines.
char g_scrollBlank[4] = "";
char g_closeBlank[4] = "";
#endif
// The draw calls of the frame.
extern int  g_facesDrawn;

// The static registrar instance.
IMPLEMENT_FACTORY(CArcturusFrame)

// The line the debug overlay prints into. Defined after the
// registrar: with the precompiled header the first .bss group is in
// reverse declaration order, and the original has it between
// g_pickList and the registrar.
char g_debugText[200];

// The members are built by their constructors; the body sets the
// values that are not 0 or empty at the start.
CArcturusFrame::CArcturusFrame()
{
    m_game.m_nextState = -1;
    m_prevState = -1;
    m_groundCursor = false;
    m_dispBmpOn = 0;
}

// The rain drops are freed first; the members are destroyed after.
CArcturusFrame::~CArcturusFrame()
{
    m_rain.erase(m_rain.begin(), m_rain.end());
}

// The context and the view of a CArcturusFrame are always the game
// world and its camera.
CArcturusContext* CArcturusFrame::GetWorld()
{
    return (CArcturusContext*)m_context;
}

CView* CArcturusFrame::GetView()
{
    return m_view;
}

// Enter the map: reset the field state, apply the world script keys
// (norotate, nomap, waterset, wavewater, extendclip, sky, news) to the
// view, and put the camera on the player.
void CArcturusFrame::Begin()
{
    m_cursorActor = 0;
    m_cursorModel = 0;
    // BUG-GFX-019: initialise cursor cell to the -1 "no cursor" sentinel.
    m_cursorX = -1;
    m_cursorZ = -1;
    g_framesSkipped = 0;
    g_framesDrawn = 0;
    m_game.m_fadeTime = 0;
    m_game.m_fade = 3;
    m_game.m_darkTo = 0;
    m_game.m_darkFrom = 0;
    m_game.m_fadeColor = 0;
    C3dFrame::Begin();
    CArcturusView* view = (CArcturusView*)m_view;
    CContext* world = m_context;
    m_980 = -1;
    m_7C4 = 0;
    m_dispBmpOn = 0;
    m_messageState = 0;
    m_messageTimer = 0;
    m_messageLine = 0;
    m_headerTimer = 0;
    m_headerFlag = 0;
    m_choiceCount = 0;
    m_choice = 0;
    m_desktop = 0;
    m_7AC = 0;
    m_eventActor = 0;
    m_speaker = 0;
    m_speakerModel = 0;
    m_speakerZone = 0;
    m_compassOn = 1;
    m_menuAllowed = 1;
    m_game.m_returnToEvent = 0;
    m_headerFlick = 0;
    int i;
    for (i = 0; i < 6; i++)
        m_crowdTime[i] = 0;
    for (i = 0; i < 5; i++)
    {
        m_capOn[i] = 0;
        m_capTime[i] = 50;
    }
    for (i = 0; i < 5; i++)
        m_pictures[i] = 0;
    ChangeState(0);
    ResetFrameTimer();
    g_mouse.Reset();
    view->SetYawNow(g_nextCameraAngle);
    view->m_keyLock = atoi(GetWorldValue("norotate").c_str());
    view->m_noMap = atoi(GetWorldValue("nomap").c_str());
    view->m_waterSet = atoi(GetWorldValue("waterset").c_str());
    view->m_waveWater = atoi(GetWorldValue("wavewater").c_str());
    view->m_extendClip = atoi(GetWorldValue("extendclip").c_str());
    view->m_skyName = GetWorldValue("sky").c_str();
    view->SetTarget(GetWorld()->m_focus->m_pos);
    m_choiceLeft = 330;
    m_choiceTop = 250;
    g_talking = 0;
    m_choiceWidth = 0;
    if (HasWorldValue("news"))
        m_compassAngle = GetWorldInt("news");
    else
        m_compassAngle = 0;
    m_playLock = 0;
    g_session.m_frame = this;
    m_compassChoice = -1;
    m_compassCount = 0;
    m_moviePlaying = 0;
    g_actionMode = 0;
}

// Leave the map: stop a movie, free the pictures, the menu and the speech
// balloons, and let the resource and texture caches drop what is unused.
void CArcturusFrame::End()
{
    if (m_moviePlaying)
        m_avi.Stop();
    C3dFrame::End();
    for (int i = 0; i < 5; i++)
    {
        if (m_pictures[i])
        {
            delete m_pictures[i];
            m_pictures[i] = 0;
        }
    }
    if (m_desktop)
    {
        delete m_desktop;
        m_desktop = 0;
    }
    m_crowds.erase(m_crowds.begin(), m_crowds.end());
    GetResMgr()->EvictIdle();
    g_textures.PurgeStale();
    g_tgaTextures.PurgeStale();
}

// Enter `state`: keep the old one, restart the
// state clock and run the state's enter code. State 6 turns the
// cutscene's channels into one schedule, ordered by tick * 12 + sub-step.
void CArcturusFrame::ChangeState(int state)
{
    int i;
    m_prevState = m_game.m_state;
    m_game.m_state = state;
    m_game.m_stateTime = 0;
    switch (state)
    {
    case 0:
        {
            if (m_desktop)
            {
                delete m_desktop;
                m_desktop = 0;
            }
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA)
            // RotP and China set the ground cursor here
            // (case 2, entering battle, still clears it, same as the DVD).
            m_groundCursor = true;
#elif defined(ARC_FAMILY_2001)
            // The 2001 family does not store the ground cursor here
            // nor in case 2.
#else
            m_groundCursor = noah::settings::current().fieldCursor;
#endif
            CArcturusContext* world = (CArcturusContext*)m_context;
            ((CArcturusView*)GetView())->m_follow = world->m_focus;
        }
        break;
    case 1:
        EnterMenu();
        break;
    case 4:
        EnterShop();
        break;
    case 7:
        EnterSystemScreen();
        break;
    case 8:
        EnterOverview();
        break;
    case 9:
        EnterScenarioSelect();
        break;
    case 10:
        EnterGameOver();
        break;
    case 2:
#if !defined(ARC_FAMILY_2001)
        m_groundCursor = false;     // not in Jewel (see case 0)
#endif
        GetWorld()->StartBattle(m_game.m_battleKind, &m_tables,
                                m_game.m_centerX, m_game.m_centerZ);
        ResetFrameTimer();
        m_game.m_battleView = 5;
        m_headerTimer = 0;
        BuildTargets(0);
        m_game.m_target = m_game.m_targets[0];
        if (!m_game.m_target)
            GetWorld()->EndBattle();
        break;
    case 3:
        SnapshotResults();
        break;
    case 6:
        {
            m_macroTick = 0;
            m_macroWait = 0;
            GetWorld()->StartMacro(m_macro);
            m_schedule.erase(m_schedule.begin(), m_schedule.end());
            for (i = 0; i < m_macro->m_channelCount; i++)
            {
                std::multimap<int, CMacroRecord*>::iterator it =
                    m_macro->m_channels[i].m_records.begin();
                while (it != m_macro->m_channels[i].m_records.end())
                {
                    int frame = it->first;
                    CMacroRecord* rec = it->second;
                    m_schedule.insert(std::pair<int, CMacroLine>(frame * 12 + rec->m_step,
                                                                 CMacroLine(rec->m_text, i)));
                    it++;
                }
            }
            m_scheduleIt = m_schedule.begin();
            m_macroState = 0;
            m_startTick = -1;
            ResetFrameTimer();
        }
        break;
    }
    g_mouse.Reset();
}

// State 5's frame function. Nothing enters state 5.
void CArcturusFrame::UpdateUnused()
{
}

// The full-screen fades: one 25-frame
// ramp per state, drawn over the whole back buffer.
void CArcturusFrame::UpdateFade()
{
    RECT rect;
    DWORD colour;
    float k;
    k = m_game.m_fadeTime / 25.0f;
    if (k < 0.0f)
        k = 0.0f;
    if (k > 1.0f)
        k = 1.0f;
    m_rc->Flush();
    rect.top = 0;
    rect.bottom = m_rc->m_height;
    rect.left = 0;
    rect.right = m_rc->m_width;
    switch (m_game.m_fade)
    {
    case 1:
        colour = (int)(k * 255.0f) << 24;
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        if (m_game.m_fadeTime >= 25)
        {
            ((CArcturusView*)GetView())->SetYawNow(m_game.m_warpAngle);
            g_nextCameraAngle = m_game.m_warpAngle;
            m_game.m_fadeTime = 0;
            m_game.m_fade = 3;
            ((CArcturusView*)GetView())->SetTarget(m_game.m_warp);
            GetWorld()->m_focus->Message(0, 3, (int)m_game.m_warp.x, (int)m_game.m_warp.z, (int)m_game.m_warp.y);
        }
        m_game.m_fadeTime++;
        }
        break;
    case 2:
        colour = (int)(k * 255.0f) << 24;
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        m_game.m_fadeTime++;
        if (m_game.m_fadeTime > 25)
        {
            // BUG-FIELD-003: restore the saved moveto destination so a party reorder during the fade cannot overwrite the arrival position.
            g_partyX = m_game.m_warp.x;
            g_partyY = m_game.m_warp.y;
            g_partyZ = m_game.m_warp.z;
            ((CArcturusView*)GetView())->SetYawNow(m_game.m_warpAngle);
            g_sceneManager.ChangeScene(m_game.m_warpMap);
        }
        }
        break;
    case 3:
        colour = m_game.m_fadeColor + ((int)((1.0f - k) * 255.0f) << 24);
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        if (m_game.m_fadeTime > 25)
            m_game.m_fade = 0;
        if (m_game.m_state == 6)
        {
            if (m_macroTick % 2 == 0)
                m_game.m_fadeTime++;
        }
        else
            m_game.m_fadeTime++;
        }
        break;
    case 4:
        colour = m_game.m_fadeColor + ((int)(k * 255.0f) << 24);
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        m_game.m_fadeTime++;
        if (m_game.m_fadeTime > 25)
            m_game.m_fade = 5;
        }
        break;
    case 5:
        colour = m_game.m_fadeColor - 0x1000000;
        m_rc->FillRect(&rect, colour, colour);
        break;
    case 6:
        colour = ((int)((1.0f - k) * 255.0f) << 24) + 0xFFFFFF;
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        if (m_game.m_fadeTime > 25)
            m_game.m_fade = 0;
        m_game.m_fadeTime++;
        }
        break;
    case 7:
        colour = ((int)(k * 255.0f) << 24) + 0xFFFFFF;
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        m_game.m_fadeTime++;
        if (m_game.m_fadeTime > 25)
            m_game.m_fade = 8;
        }
        break;
    case 8:
        colour = 0xFFFFFFFF;
        m_rc->FillRect(&rect, colour, colour);
        break;
    case 9:
        colour = ((int)(k * 255.0f) << 24) + 0xFFFFFF;
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        m_game.m_fadeTime++;
        if (m_game.m_fadeTime > 25)
            g_sceneManager.ChangeScene("logo");
        }
        break;
    case 10:
        if (m_game.m_darkTo > m_game.m_darkFrom)
            colour = ((int)((m_game.m_darkTo - m_game.m_darkFrom) * k) << 24) + (m_game.m_darkFrom << 24);
        else
            colour = 0 - ((int)((m_game.m_darkFrom - m_game.m_darkTo) * k) << 24) + (m_game.m_darkFrom << 24);
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground && m_game.m_fadeTime < 25)
            m_game.m_fadeTime++;
        break;
    case 11:
        colour = (int)((1.0f - k) * m_game.m_darkTo) << 24;
        m_rc->FillRect(&rect, colour, colour);
        if (!noah::settings::redrawingBackground)
        {
        if (m_game.m_fadeTime < 25)
            m_game.m_fadeTime++;
        else
        {
            m_game.m_fade = 0;
            m_game.m_darkTo = 0;
            m_game.m_darkFrom = 0;
        }
        }
        break;
    }
}

// The main loop: one iteration per frame until
// the frame is stopped or the window is closed.
void CArcturusFrame::Run()
{
    CTextRes* script = (CTextRes*)GetWorld()->m_script;
    if (HasWorldValue("startmacro"))
    {
        m_macro = dynamic_cast<CMacroRes*>(GetResMgr()->Get(GetWorldValue("startmacro")));
        m_game.m_nextState = 6;
    }
    else
    {
        int line = script->FindLabel("Frame::Init") + 1;
        if (line != 0)
            RunScript(line, g_frameInitName, &m_mapIfStack);
    }
    if (g_musicGroup != -1 && g_musicTrack != -1)
    {
#if defined(ARC_RELEASE_CHINA)
        // China: no disc check
        // before the first PlayMusic (as in both scripts' playcd).
#else
        if (!CheckMusicDisc(g_musicGroup))
            AskDisc(g_musicGroup);
#endif
        PlayMusic(g_musicGroup, g_musicTrack);
    }
    while (m_running && !g_quit)
    {
        int partySize = GetWorld()->m_party.size();
        if (!MusicWatchdog())
        {
            int track = g_musicTrack;
            StopMusic();
#if defined(ARC_RELEASE_CHINA)
            // China: no disc check on the watchdog restart either.
#else
            if (!CheckMusicDisc(g_musicGroup))
                AskDisc(g_musicGroup);
#endif
            PlayMusic(g_musicGroup, track);
        }
        PumpMessages();
        g_mouse.Poll();
        g_pads.Update();
        if (m_game.m_nextState != -1)
        {
            ChangeState(m_game.m_nextState);
            m_game.m_nextState = -1;
        }
        if (m_game.m_returnToEvent)
        {
            m_game.m_returnToEvent = 0;
            m_game.m_state = 6;
        }
        if (m_7C4 > 2)
        {
            float fade = 1.0f;
            if (m_7C4 < 50)
                fade = m_7C4 / 50.0f;
            if (m_7C4 > 250)
                fade = (300 - m_7C4) / 50.0f;
            if (fade < 0.0f)
                fade = 0.0f;
            if (fade > 1.0f)
                fade = 1.0f;
            fade = 1.0f - fade;
            g_dispBmp.Draw();
            if (m_rc->BeginScene())
            {
                RECT rect;
                rect.top = 0;
                rect.bottom = m_rc->m_height;
                rect.left = 0;
                rect.right = m_rc->m_width;
                DWORD colour = ((int)(fade * 255.0f) << 24) + 0xFFFFFF;
                m_rc->FillRect(&rect, colour, colour);
                m_rc->EndScene();
            }
            if (!noah::settings::redrawingBackground)
            {
                noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::FieldFade);
                m_rc->Present();
                if (m_7C4 == 3)
                    m_7AC = 0;
                m_7C4--;
            }
        }
        else if (m_7C4 == 1)
        {
            if (m_rc->BeginScene())
            {
                RECT rect;
                rect.top = 0;
                rect.bottom = m_rc->m_height;
                rect.left = 0;
                rect.right = m_rc->m_width;
                DWORD colour = 0xFFFFFFFF;
                m_rc->FillRect(&rect, colour, colour);
                m_rc->EndScene();
                g_dispBmp.Release();
            }
            if (!noah::settings::redrawingBackground)
            {
                noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::FieldWhite);
                m_rc->Present();
                m_7C4--;
            }
        }
        else
        {
            switch (m_game.m_state)
            {
            case 0: UpdateField(); break;
            case 1: UpdateMenu(); break;
            case 2: UpdateBattle(); break;
            case 3: UpdateResults(); break;
            case 4: UpdateShop(); break;
            case 7: UpdateSystemScreen(); break;
            case 9: UpdateScenarioSelect(); break;
            case 10: UpdateGameOver(); break;
            case 5: UpdateUnused(); break;
            case 6: UpdateMacro(); break;
            case 8: UpdateOverview(); break;
            default: ShowError("oops"); break;
            }
        }
        m_game.m_stateTime++;
        if (g_timeAttackOn && g_timeAttackEnd > g_timeAttackStart)
            g_timeAttackStart = g_session.GetClock();
    }
}

// Scroll the message window up one line.
void CArcturusFrame::ScrollMessage()
{
    for (int i = 0; i < 4; i++)
        m_messageLines[i] = m_messageLines[i + 1];
    m_messageLines[4] = std::string(g_scrollBlank);
    m_messageLine = 3;
}

// Empty the message window.
void CArcturusFrame::CloseMessage()
{
    if (m_messageState == 4)
        noah::dialogue::endWindow();
    m_messageFlow.clear();
    m_messageOverflowRepeat = false;
    for (int i = 0; i < 5; i++)
        m_messageLines[i] = std::string(g_closeBlank);
    m_messageLine = 0;
    if (m_messageStyle == 1)
        m_messageFast = 1;
    else
        m_messageFast = 0;
    m_portrait.erase();
}

void CArcturusFrame::AddChar(int c)
{
    m_messageLines[m_messageLine] += (char)c;
    m_messageFlow += (char)c;
}

void CArcturusFrame::AddChar(int lead, int trail)
{
    m_messageLines[m_messageLine] += (char)lead;
    m_messageLines[m_messageLine] += (char)trail;
    m_messageFlow += (char)lead;
    m_messageFlow += (char)trail;
}

// RotP, China and the 2001 family have neither AddCharToPrevLine nor
// IsKinsoku: in those releases AddChar(int, int) is followed directly by
// UpdateMessage.
#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
void CArcturusFrame::AddCharToPrevLine(int lead, int trail)
{
    if (m_messageLine > 0)
    {
        m_messageLines[m_messageLine - 1] += (char)lead;
        m_messageLines[m_messageLine - 1] += (char)trail;
        m_messageFlow += (char)lead;
        m_messageFlow += (char)trail;
    }
    else
    {
        m_messageLines[0] += (char)lead;
        m_messageLines[0] += (char)trail;
        m_messageFlow += (char)lead;
        m_messageFlow += (char)trail;
    }
}

#endif

#if !defined(ARC_RELEASE_ROTP) && !defined(ARC_RELEASE_CHINA) && !defined(ARC_FAMILY_2001)
int __fastcall IsKinsoku(int lead, int trail)
{
    if (lead == 0x81)
    {
        if (trail == 0x49 || trail == 0x48 || trail == 0x42 || trail == 0x41 ||
            trail == 0x6A || trail == 0x76 || trail == 0x63 || trail == 0x5B)
            return 1;
    }
    if (lead == 0x82)
    {
        if (trail == 0x9F || trail == 0xA1 || trail == 0xA3 || trail == 0xA5 || trail == 0xA7)
            return 1;
        if (trail == 0xE1 || trail == 0xE3 || trail == 0xE5)
            return 1;
    }
    if (lead == 0x83)
    {
        if (trail == 0x40 || trail == 0x42 || trail == 0x44 || trail == 0x46 || trail == 0x48)
            return 1;
        if (trail == 0x83 || trail == 0x85 || trail == 0x87)
            return 1;
    }
    return 0;
}

#endif

static int PortraitWrapLimit(CRC* rc, int extra)
{
    int extraWidth = rc->m_halfWidth - 320;
    if (extraWidth > 270)
        extraWidth = 270;
    return extraWidth + extra;
}

static bool FieldLineTooWide(CRC* rc, const std::string& portrait, int width)
{
    if (portrait.empty())
        return width > 562;
    return width > PortraitWrapLimit(rc, 292);
}

static bool BattleLineTooWide(CRC* rc, const std::string& portrait, int width)
{
    if (portrait.empty())
        return width > 570;
    return width > PortraitWrapLimit(rc, 300);
}

void CArcturusFrame::ReflowMessage(bool battle)
{
    std::string lines[5];
    int line = 0;
    int last = 0;
    int wrapped = 0;
    const std::string& flow = m_messageFlow;
    size_t i = 0;

    auto scrollOnce = [&]() {
        for (int k = 0; k < 4; k++)
            lines[k] = lines[k + 1];
        lines[4].clear();
        line = 3;
    };
    auto overflow = [&]() {
        if (battle)
        {
            scrollOnce();
        }
        else
        {
            scrollOnce();
            scrollOnce();
            line = 2;
        }
    };
    auto add1 = [&](unsigned char c) {
        lines[line] += (char)c;
    };
    auto add2 = [&](unsigned char lead, unsigned char trail) {
        lines[line] += (char)lead;
        lines[line] += (char)trail;
    };
    auto addPrev = [&](unsigned char lead, unsigned char trail) {
        if (line > 0)
        {
            lines[line - 1] += (char)lead;
            lines[line - 1] += (char)trail;
        }
        else
        {
            lines[0] += (char)lead;
            lines[0] += (char)trail;
        }
    };
    auto tooWide = [&](int width) {
        return battle ? BattleLineTooWide(m_rc, m_portrait, width)
                      : FieldLineTooWide(m_rc, m_portrait, width);
    };

    while (i < flow.size())
    {
        unsigned char c = (unsigned char)flow[i];
        if (c == 0)
        {
            if (battle)
                last = 0;
            line++;
            bool overflowed = false;
            if (line == 5)
            {
                line = 4;
                overflow();
                overflowed = true;
            }
            // The scroll leaves the finished line in the box, and the
            // typewriter then advances once more. That second advance is
            // not stored, because it depends on the width at the time.
            if (overflowed && !(m_messageState == 3 && m_messageChar >= (int)m_messageText.size()))
            {
                line++;
                if (line == 5)
                {
                    line = 4;
                    overflow();
                }
            }
            i++;
            continue;
        }

        bool pair = c >= 0x80 || c == '&';
        bool haveTrail = pair && i + 1 < flow.size() && (unsigned char)flow[i + 1] != 0;
        unsigned char c2 = haveTrail ? (unsigned char)flow[i + 1] : 0;

        if (noah::settings::current().wordWrapLookahead)
        {
            int width = GetStringWidth(lines[line].c_str());
            bool startWord = battle
                ? ((last == 0x20 && c != 0x20) || (last != 0x80 && tooWide(width)))
                : ((last == 0x20 && c != 0x20) || (last != 0x80 && tooWide(width)));
            if (startWord)
            {
                int prev = 0;
                for (size_t j = i + 1; j < flow.size(); j++)
                {
                    if ((unsigned char)flow[j] == 0)
                        break;
                    std::string trial = lines[line] + flow.substr(i, j - i + 1);
                    int ch = (unsigned char)flow[j];
                    if ((ch >= 0x80 || ch == 0x26) && j + 1 < flow.size() && (unsigned char)flow[j + 1] != 0)
                        j++;
                    bool end = j == flow.size() - 1 || (j + 1 < flow.size() && (unsigned char)flow[j + 1] == 0);
                    if ((prev == 0x20 && ch != 0x20) || end)
                    {
                        if (tooWide(GetStringWidth(trial.c_str())))
                        {
                            line++;
                            if (!battle)
                                wrapped = 1;
                            if (line == 5)
                            {
                                line = 4;
                                overflow();
                            }
                        }
                        break;
                    }
                    prev = ch;
                }
            }
        }

        if (!battle)
        {
            int width = GetStringWidth(lines[line].c_str());
            if (tooWide(width))
            {
                line++;
                wrapped = 1;
                if (line == 5)
                {
                    line = 4;
                    overflow();
                }
            }
            last = c;
            if (pair)
            {
                if (haveTrail)
                {
                    if (wrapped)
                    {
                        if (IsKinsoku(c, c2))
                            addPrev(c, c2);
                        else
                            add2(c, c2);
                    }
                    else
                        add2(c, c2);
                    i += 2;
                }
                else
                {
                    add1(c);
                    i++;
                }
            }
            else
            {
                add1(c);
                i++;
            }
            wrapped = 0;
        }
        else
        {
            last = c;
            if (pair)
            {
                if (haveTrail)
                {
                    add2(c, c2);
                    i += 2;
                }
                else
                {
                    add1(c);
                    i++;
                }
            }
            else
            {
                add1(c);
                i++;
            }
            int width = GetStringWidth(lines[line].c_str());
            if (tooWide(width))
            {
                line++;
                if (line == 5)
                {
                    line = 4;
                    overflow();
                }
            }
        }
    }

    for (int k = 0; k < 5; k++)
        m_messageLines[k] = lines[k];
    m_messageLine = line;
    if (m_messageState == 3)
        m_messageState = 2;
    g_lastMessageChar = last;
    g_messageWrapped = 0;
}

// The message window typewriter, a state machine on m_messageState.
void CArcturusFrame::UpdateMessage()
{
    unsigned char c2;
    int width;
    unsigned char c;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    // The lookahead's character. Its slot (ebp-0x18) is above the
    // loop's i (-0x1c) and prev (-0x20), so it belongs to this scope.
    int ch;
#endif

    if (m_rc && (m_messageLayoutWidth != m_rc->m_width || m_messageLayoutHeight != m_rc->m_height))
    {
        if (m_messageLayoutWidth != 0 && m_messageState > 1 && m_messageState != 4 && !m_messageFlow.empty())
            ReflowMessage(false);
        m_messageLayoutWidth = m_rc->m_width;
        m_messageLayoutHeight = m_rc->m_height;
    }

    switch (m_messageState)
    {
    case 0:
        return;
    case 1:
        if (m_messageTimer > 2)
        {
            m_messageTimer = 0;
            m_messageState = 2;
            m_messageChar = 0;
            CloseMessage();
        }
        break;
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    // China and the 2001 family have RotP's word-wrap lookahead too
    // (with the differences marked below).
    case 2:
    next:
        {
            if (m_messageChar >= m_messageText.size())
            {
                if (m_messageOverflowRepeat)
                    m_messageOverflowRepeat = false;
                else
                    m_messageFlow.push_back('\0');
                m_messageLine++;
                if (m_messageLine == 5)
                {
                    m_messageLine = 4;
                    m_messageTimer = 0;
                    m_messageState = 3;
                    m_messageOverflowRepeat = true;
                    break;
                }
                m_messageChar = 0;
                m_messageState = 7;
                if (m_speaker)
                    m_speaker->Message(0, 0xD, 0, 0, 0);
                if (m_speakerModel)
                    m_speakerModel->Message(0, 0xD, 0, 0, 0);
                if (m_speakerZone)
                    m_speakerZone->Resume();
                return;
            }
            c = m_messageText[m_messageChar++];
#if defined(ARC_FAMILY_2001)
            // The 2001 family: only a non-space after a space looks
            // ahead. There is no GetStringWidth of the current line before
            // the loop.
            if (g_lastMessageChar == 0x20 && c != 0x20)
#else
            width = GetStringWidth(m_messageLines[m_messageLine].c_str());
            // One condition: after a space, a non-space always looks
            // ahead; otherwise only a line that is already too wide
            // does, and never after a lead byte of exactly 0x80.
            if ((g_lastMessageChar == 0x20 && c != 0x20) ||
                (g_lastMessageChar != 0x80 &&
                 ((m_portrait.empty() && width > 562) ||
                  (!m_portrait.empty() &&
                   width > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 292))))
#endif
            {
                int prev = 0;
                for (unsigned i = m_messageChar; i < m_messageText.size(); i++)
                {
                    std::string trial = m_messageLines[m_messageLine]
                        + m_messageText.substr(m_messageChar - 1, i - m_messageChar + 1);
                    ch = m_messageText[i];
                    // BUG-RSA-033: signed char makes the lead-byte test never fire, and the
                    // skip can run past the end of the text.
                    if (((unsigned char)ch >= 0x80 || ch == 0x26) && i + 1 < m_messageText.size())
                        i++;
                    if ((prev == 0x20 && ch != 0x20) || i == m_messageText.size() - 1)
                    {
                        int tw = GetStringWidth(trial.c_str());
#if defined(ARC_FAMILY_2001)
                        // The 2001 family uses the limits 580 and 310.
                        if ((m_portrait.empty() && tw > 580) ||
                            (!m_portrait.empty() &&
                             tw > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 310))
#else
                        if ((m_portrait.empty() && tw > 562) ||
                            (!m_portrait.empty() &&
                             tw > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 292))
#endif
                        {
#if defined(ARC_FAMILY_2001)
                            // The 2001 family does not call c_str() on the trial line here.
#elif defined(ARC_RELEASE_CHINA)
                            // China:
                            // the same dropped c_str(), and the format stays
                            // in .data with no code referring to it (a debug
                            // print compiled out to a comma expression).
                            ("wrapline : %s, %d, %d s:%d\n", trial.c_str());
#else
                            // c_str() with the result dropped.
                            trial.c_str();
#endif
                            m_messageLine++;
                            if (m_messageLine == 5)
                            {
                                m_messageTimer = 0;
                                m_messageState = 3;
                                m_messageChar--;
                                goto wrapped;
                            }
                        }
                        break;
                    }
                    prev = ch;
                }
            }
            g_lastMessageChar = c;
            if (c >= 0x80 || c == '&')
            {
                // BUG-RSA-016: a lone lead byte or '&' at the end of the text reads past it.
                if (m_messageChar < m_messageText.size())
                {
                    c2 = m_messageText[m_messageChar++];
                    AddChar(c, c2);
                }
                else
                    AddChar(c);
            }
            else
                AddChar(c);
            if (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(5) == 1 ||
                g_mouse.GetLeftButton() == 1)
                m_messageFast = 1;
        }
        if (m_messageFast)
            goto next;
    wrapped:
        break;

#else
    case 2:
    next:
        {
            if (m_messageChar >= m_messageText.size())
            {
                if (m_messageOverflowRepeat)
                    m_messageOverflowRepeat = false;
                else
                    m_messageFlow.push_back('\0');
                m_messageLine++;
                if (m_messageLine == 5)
                {
                    m_messageLine = 4;
                    m_messageTimer = 0;
                    m_messageState = 3;
                    m_messageOverflowRepeat = true;
                    break;
                }
                m_messageChar = 0;
                m_messageState = 7;
                if (m_speaker)
                    m_speaker->Message(0, 0xD, 0, 0, 0);
                if (m_speakerModel)
                    m_speakerModel->Message(0, 0xD, 0, 0, 0);
                if (m_speakerZone)
                    m_speakerZone->Resume();
                return;
            }
            if (m_messageChar == m_messageText.size())
                Trace(999);
            c = m_messageText[m_messageChar++];
            if (noah::settings::current().wordWrapLookahead)
            {
                width = GetStringWidth(m_messageLines[m_messageLine].c_str());
                if ((g_lastMessageChar == 0x20 && c != 0x20) ||
                    (g_lastMessageChar != 0x80 &&
                     ((m_portrait.empty() && width > 562) ||
                      (!m_portrait.empty() &&
                       width > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 292))))
                {
                    int prev = 0;
                    for (unsigned i = m_messageChar; i < m_messageText.size(); i++)
                    {
                        std::string trial = m_messageLines[m_messageLine]
                            + m_messageText.substr(m_messageChar - 1, i - m_messageChar + 1);
                        int ch = m_messageText[i];
                        if (((unsigned char)ch >= 0x80 || ch == 0x26) && i + 1 < m_messageText.size())
                            i++;
                        if ((prev == 0x20 && ch != 0x20) || i == m_messageText.size() - 1)
                        {
                            int tw = GetStringWidth(trial.c_str());
                            if ((m_portrait.empty() && tw > 562) ||
                                (!m_portrait.empty() &&
                                 tw > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 292))
                            {
                                m_messageLine++;
                                g_messageWrapped = 1;
                                if (m_messageLine == 5)
                                {
                                    m_messageTimer = 0;
                                    m_messageState = 3;
                                    m_messageChar--;
                                    goto wrapped;
                                }
                            }
                            break;
                        }
                        prev = ch;
                    }
                }
            }
            width = GetStringWidth(m_messageLines[m_messageLine].c_str());
            if ((m_portrait.empty() && width > 562) ||
                (!m_portrait.empty() &&
                 width > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 292))
            {
                m_messageLine++;
                g_messageWrapped = 1;
                if (m_messageLine == 5)
                {
                    m_messageTimer = 0;
                    m_messageState = 3;
                    m_messageChar--;
                    goto wrapped;   // a forward goto, not break: the original jumps through a stub at the end
                }
            }
            g_lastMessageChar = c;
            if (c >= 0x80 || c == '&')
            {
                // BUG-RSA-016: a lone lead byte or '&' at the end of the text reads past it.
                if (m_messageChar < m_messageText.size())
                {
                    c2 = m_messageText[m_messageChar++];
                    if (g_messageWrapped)
                {
#if defined(ARC_RELEASE_ROTP)
                    // RotP has no IsKinsoku and no AddCharToPrevLine;
                    // UpdateMessage always calls AddChar(c, c2).
                    AddChar(c, c2);
#else
                    if (IsKinsoku(c, c2))
                        AddCharToPrevLine(c, c2);
                    else
                        AddChar(c, c2);
#endif
                    g_messageWrapped = 0;
                }
                    else
                        AddChar(c, c2);
                }
                else
                {
                    Trace(999900);
                    AddChar(c);
                }
            }
            else
                AddChar(c);
            g_messageWrapped = 0;
            if (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(5) == 1 ||
                g_mouse.GetLeftButton() == 1)
                m_messageFast = 1;
        }
        if (m_messageFast)
            goto next;
    wrapped:
        break;
#endif
    case 3:
        if (m_messageTimer > 18)
        {
            ScrollMessage();
            ScrollMessage();
            m_messageTimer = 0;
            m_messageState = 2;
            m_messageLine = 2;
        }
        break;
    case 4:
        if (m_messageTimer > 2)
        {
            m_messageTimer = 0;
            m_messageState = 0;
        }
        break;
    }
    m_messageTimer++;
}

// The battle event message window: UpdateMessage without the kinsoku
// rule, the speaker callbacks or the overflow checks; it resumes the
// battle event interpreter when the text runs out.
void CArcturusFrame::UpdateBattleMessage()
{
    unsigned char c2;
    int width;
    unsigned char c;

    if (m_rc && (m_messageLayoutWidth != m_rc->m_width || m_messageLayoutHeight != m_rc->m_height))
    {
        if (m_messageLayoutWidth != 0 && m_messageState > 1 && m_messageState != 4 && !m_messageFlow.empty())
            ReflowMessage(true);
        m_messageLayoutWidth = m_rc->m_width;
        m_messageLayoutHeight = m_rc->m_height;
    }

    switch (m_messageState)
    {
    case 0:
        return;
    case 1:
        if (m_messageTimer > 2)
        {
            m_messageTimer = 0;
            m_messageState = 2;
            m_messageChar = 0;
            CloseMessage();
        }
        break;
    case 2:
    next:
        if (m_messageChar >= m_messageText.size())
        {
            if (m_messageOverflowRepeat)
                m_messageOverflowRepeat = false;
            else
                m_messageFlow.push_back('\0');
            m_messageLine++;
            if (m_messageLine == 5)
            {
                m_messageLine = 4;
                m_messageTimer = 0;
                m_messageState = 3;
                m_messageOverflowRepeat = true;
                break;
            }
            m_messageChar = 0;
            m_messageState = 7;
            RunBattleEvent(m_eventResume, &m_ifStack, &m_eventStack);
            return;
        }
        c = m_messageText[m_messageChar++];
        if (noah::settings::current().wordWrapLookahead)
        {
            static int battlePrev = 0;
            if (m_messageChar == 1)
                battlePrev = 0;
            width = GetStringWidth(m_messageLines[m_messageLine].c_str());
            if ((battlePrev == 0x20 && c != 0x20) ||
                (battlePrev != 0x80 &&
                 ((m_portrait.empty() && width > 570) ||
                  (!m_portrait.empty() &&
                   width > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 300))))
            {
                int prev = 0;
                for (unsigned i = m_messageChar; i < m_messageText.size(); i++)
                {
                    std::string trial = m_messageLines[m_messageLine]
                        + m_messageText.substr(m_messageChar - 1, i - m_messageChar + 1);
                    int ch = m_messageText[i];
                    if (((unsigned char)ch >= 0x80 || ch == 0x26) && i + 1 < m_messageText.size())
                        i++;
                    if ((prev == 0x20 && ch != 0x20) || i == m_messageText.size() - 1)
                    {
                        int tw = GetStringWidth(trial.c_str());
                        if ((m_portrait.empty() && tw > 570) ||
                            (!m_portrait.empty() &&
                             tw > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 300))
                        {
                            m_messageLine++;
                            if (m_messageLine == 5)
                            {
                                m_messageLine = 4;
                                m_messageTimer = 0;
                                m_messageState = 3;
                                m_messageChar--;
                                break;
                            }
                        }
                        break;
                    }
                    prev = ch;
                }
                if (m_messageState == 3)
                    break;
            }
            battlePrev = c;
        }
        if (c >= 0x80 || c == '&')
        {
            c2 = m_messageText[m_messageChar++];
            AddChar(c, c2);
        }
        else
            AddChar(c);
        width = GetStringWidth(m_messageLines[m_messageLine].c_str());
        if (m_portrait.empty())
        {
            if (width > 570)
                m_messageLine++;
        }
        else if (width > (m_rc->m_halfWidth - 320 > 270 ? 270 : m_rc->m_halfWidth - 320) + 300)
            m_messageLine++;
        if (m_messageLine == 5)
        {
            m_messageLine = 4;
            m_messageTimer = 0;
            m_messageState = 3;
            break;
        }
        if (m_messageLine == 5)
        {
            m_messageLine = 4;
            m_messageTimer = 0;
            m_messageState = 3;
            break;
        }
        if (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(5) == 1 ||
            g_mouse.GetLeftButton() == 1)
            m_messageFast = 1;
        if (m_messageFast)
            goto next;
        break;
    case 3:
        if (m_messageTimer > 9)
        {
            ScrollMessage();
            m_messageTimer = 0;
            m_messageState = 2;
        }
        break;
    case 4:
        if (m_messageTimer > 2)
        {
            m_messageTimer = 0;
            m_messageState = 0;
        }
        break;
    }
    m_messageTimer++;
}

// The screen effects, once a frame.
void CArcturusFrame::UpdateEffects()
{
    int i;

    for (i = 0; i < 5; i++)
    {
        if (m_capOn[i] > 0)
        {
            m_capOn[i]++;
            if (m_capOn[i] >= m_capTime[i] * 3)
                m_capOn[i] = 0;
        }
    }
    for (i = 0; i < 6; i++)
    {
        if (m_crowdTime[i] > 0)
            m_crowdTime[i]--;
    }
    if (m_quakeTime != -1 && m_fxMode != 4)
    {
        m_quakeTime = -1;
        ((C3dView*)GetView())->SetShake(0, 0, 0);
    }
    switch (m_fxMode)
    {
    case 0:
        return;
    case 1:
        if (m_fxCounter > 5)
            m_fxMode = 0;
        break;
    case 2:
        if (m_fxCounter >= m_vilTime)
        {
            m_fxMode = 0;
            m_vilTime = 0;
        }
        break;
    case 4:
        m_quakeOffset = ((C3dView*)GetView())->GetTarget();
        if (m_fxCounter > m_quakeTime && m_quakeTime != -1)
        {
            m_fxMode = 0;
            ((C3dView*)GetView())->SetShake(0, 0, 0);
        }
        else if (m_fxCounter % 2 == 0)
        {
            m_quakeScale *= -1.0f;
            switch (m_quakeAxis)
            {
            case 0:
                ((C3dView*)GetView())->SetShake(m_quakeScale, 0, 0);
                break;
            case 1:
                ((C3dView*)GetView())->SetShake(0, m_quakeScale, 0);
                break;
            case 2:
                ((C3dView*)GetView())->SetShake(0, 0, m_quakeScale);
                break;
            }
        }
        break;
    }
    m_fxCounter++;
}

void CArcturusFrame::TickCaption()
{
    if (m_headerTimer != 0)
        m_headerTimer--;
}

// Whether something on screen still runs: an effect, a crowd text, a
// balloon, the header, a message or a `choose` menu.
int CArcturusFrame::IsScreenBusy()
{
    if (m_fxMode > 0)
        return 1;
    for (int i = 0; i < 6; i++)
    {
        if (m_crowdTime[i] > 0)
            return 1;
    }
    if (m_crowds.size())
        return 1;
    if (m_headerTimer != 0)
        return 1;
    if (!m_message.empty())
        return 1;
    if (m_messageState > 1 && m_messageState != 4)
        return 1;
    if (m_choiceCount != 0)
        return 1;
    if (m_compassOn != 0)
        return 1;
    return 0;
}

void CArcturusFrame::DrawCaptions()
{
    RECT drect;
    CTexture* pTexture;
    float ft;
    int c;
    int sc;
    int w;
    int x;
    int y;
    int sw;
    CSysexCrowd* crowd;
    int xNew;
    int y2;
    int minEdge;

    switch (m_fxMode)
    {
    case 1:
        drect.top = 0;
        drect.bottom = m_rc->m_height;
        drect.left = 0;
        drect.right = m_rc->m_width;
        m_rc->FillRect(&drect, 0xFFFFFFFF, 0xFFFFFFFF);
        break;
    case 2:
        if (m_fxCounter < m_vilTime / 3)
        {
            if (m_game.m_fade == 2)
                ft = 1.0f;
            else
                ft = (float)m_fxCounter / (m_vilTime / 3);
        }
        else if (m_fxCounter > m_vilTime * 2 / 3)
            ft = (float)(m_vilTime - m_fxCounter + 1) / (m_vilTime / 3);
        else
            ft = 1.0f;
        if (m_vilStyle == 0)
        {
            drect.top = m_rc->m_height - 140;
            drect.bottom = m_rc->m_height - 12;
            drect.left = m_rc->m_halfWidth - 251;
            drect.right = m_rc->m_halfWidth + 5;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[0].c_str()), ft, 0xFFFFFF, 1, 1);
            drect.left = m_rc->m_halfWidth + 5;
            drect.right = m_rc->m_halfWidth + 261;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[1].c_str()), ft, 0xFFFFFF, 1, 1);
        }
        else if (m_vilStyle == 1)
        {
            drect.top = 64;
            drect.bottom = 128;
            drect.left = m_rc->m_width - 531;
            drect.right = m_rc->m_width - 275;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[0].c_str()), ft, 0xFFFFFF, 1, 1);
            drect.left = m_rc->m_width - 275;
            drect.right = m_rc->m_width - 19;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[1].c_str()), ft, 0xFFFFFF, 1, 1);
        }
        else if (m_vilStyle == 2)
        {
            drect.top = m_rc->m_height - m_rc->m_height * 256 / 480;
            drect.bottom = m_rc->m_height;
            drect.left = m_rc->m_halfWidth - m_rc->m_width * 256 / 640;
            drect.right = m_rc->m_halfWidth;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[0].c_str()), ft, 0xFFFFFF, 1, 1);
            drect.left = m_rc->m_halfWidth;
            drect.right = m_rc->m_halfWidth + m_rc->m_width * 256 / 640;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[1].c_str()), ft, 0xFFFFFF, 1, 1);
        }
        else
        {
            drect.top = m_rc->m_height - 96;
            drect.bottom = m_rc->m_height - 32;
            drect.left = m_rc->m_width - 531;
            drect.right = m_rc->m_width - 275;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[0].c_str()), ft, 0xFFFFFF, 1, 1);
            drect.left = m_rc->m_width - 275;
            drect.right = m_rc->m_width - 19;
            m_rc->DrawTexture(&drect, g_tgaTextures.Get(m_vilName[1].c_str()), ft, 0xFFFFFF, 1, 1);
        }
        break;
    case 3:
        if (!m_memo)
            break;
        // The four quarters of hesa.tga close in from both sides.
        drect.left = 0;
        drect.top = m_rc->m_height / 2;
        drect.right = m_rc->m_width / 2;
        drect.bottom = m_rc->m_height;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("\xc8\xb8\xbb\xf3.tga"), 1.0f, 0xFFFFFF, 1, 1);
#else
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("hesa.tga"), 1.0f, 0xFFFFFF, 1, 1);
#endif
        drect.left = 0;
        drect.top = m_rc->m_height / 2;
        drect.right = m_rc->m_width / 2;
        drect.bottom = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("\xc8\xb8\xbb\xf3.tga"), 1.0f, 0xFFFFFF, 1, 1);
#else
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("hesa.tga"), 1.0f, 0xFFFFFF, 1, 1);
#endif
        drect.left = m_rc->m_width;
        drect.top = m_rc->m_height / 2;
        drect.right = m_rc->m_width / 2;
        drect.bottom = m_rc->m_height;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("\xc8\xb8\xbb\xf3.tga"), 1.0f, 0xFFFFFF, 1, 1);
#else
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("hesa.tga"), 1.0f, 0xFFFFFF, 1, 1);
#endif
        drect.left = m_rc->m_width;
        drect.top = m_rc->m_height / 2;
        drect.right = m_rc->m_width / 2;
        drect.bottom = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("\xc8\xb8\xbb\xf3.tga"), 1.0f, 0xFFFFFF, 1, 1);
#else
        m_rc->DrawTexture(&drect, g_tgaTextures.Get("hesa.tga"), 1.0f, 0xFFFFFF, 1, 1);
#endif
        break;
    }

    // The five `header` captions fade in, hold and fade out over
    // three times their time.
    for (c = 0; c < 5 && !noah::dialogue::hideMessageBox(); c++)
    {
        if (m_capOn[c] > 0)
        {
            if (m_capOn[c] < m_capTime[c])
            {
                if (m_game.m_fade == 2)
                    ft = 1.0f;
                else
                    ft = (float)m_capOn[c] / m_capTime[c];
            }
            else if (m_capOn[c] > m_capTime[c] * 2)
                ft = (float)(m_capTime[c] * 3 - m_capOn[c] + 1) / m_capTime[c];
            else
                ft = 1.0f;
            pTexture = g_tgaTextures.Get(m_capText[c].c_str());
            sc = 1;
            if (g_i)
                sc = 2;
            switch (c)
            {
            case 0:     // top right
                drect.top = 64;
                drect.bottom = pTexture->m_height * sc + 64;
                drect.left = m_rc->m_width - pTexture->m_width * sc - 1;
                drect.right = m_rc->m_width - 1;
                break;
            case 1:     // bottom right
                drect.bottom = m_rc->m_height - 64;
                drect.top = m_rc->m_height - 64 - pTexture->m_height * sc;
                drect.left = m_rc->m_width - pTexture->m_width * sc - 1;
                drect.right = m_rc->m_width - 1;
                break;
            case 2:     // top left
                drect.top = 64;
                drect.bottom = pTexture->m_height * sc + 64;
                drect.left = 0;
                drect.right = pTexture->m_width * sc;
                break;
            case 3:     // bottom left
                drect.bottom = m_rc->m_height - 64;
                drect.top = m_rc->m_height - 64 - pTexture->m_height * sc;
                drect.left = 0;
                drect.right = pTexture->m_width * sc;
                break;
            case 4:     // centre
                drect.top = m_rc->m_halfHeight - pTexture->m_height * sc / 2;
                drect.bottom = m_rc->m_halfHeight + pTexture->m_height * sc / 2;
                drect.left = m_rc->m_halfWidth - pTexture->m_width * sc / 2;
                drect.right = m_rc->m_halfWidth + pTexture->m_width * sc / 2;
                break;
            }
            if (m_headerFlick != 0)
            {
                m_headerFlick--;
                if (m_headerFlick / 25 % 2 == 0)
                    m_rc->DrawTexture(&drect, pTexture, ft, 0xFFFFFF, 1, 1);
            }
            else
                m_rc->DrawTexture(&drect, pTexture, ft, 0xFFFFFF, 1, 1);
        }
    }

    // The six fixed crowd texts, on a name plate.
    for (c = 0; c < 6 && !noah::dialogue::hideMessageBox(); c++)
    {
        w = GetStringWidth(m_crowdText[c].c_str()) + 40;
        if (m_crowdTime[c] > 0)
        {
            switch (c)
            {
            case 0:
                x = m_rc->m_width * 50 / 640;
                y = m_rc->m_height * 50 / 480;
                break;
            case 1:
                x = m_rc->m_halfWidth - w / 2;
                y = m_rc->m_height * 50 / 480;
                break;
            case 2:
                x = m_rc->m_width - m_rc->m_width * 50 / 640 - w;
                y = m_rc->m_height * 50 / 480;
                break;
            case 3:
                x = m_rc->m_width * 50 / 640;
                y = m_rc->m_height * 350 / 480;
                break;
            case 4:
                x = m_rc->m_halfWidth - w / 2;
                y = m_rc->m_height * 350 / 480;
                break;
            case 5:
                x = m_rc->m_width - m_rc->m_width * 50 / 640 - w;
                y = m_rc->m_height * 350 / 480;
                break;
            }
            DrawFrameRow(m_rc, x, y, (w - 40) / 40, m_crowdType[c], 0xFFFFFFFF);
        }
    }

    // The speech balloons, kept on screen.
    std::list<CSysexCrowd*>::iterator crowdIt = m_crowds.begin();
    while (crowdIt != m_crowds.end() && !noah::dialogue::hideMessageBox())
    {
        crowd = *crowdIt;
        minEdge = m_rc->m_width * 20 / 640;
        sw = GetStringWidth(crowd->m_text.c_str()) + 40;
        if (crowd->m_textX - sw / 2 > m_rc->m_width - sw - 5)
            xNew = m_rc->m_width - sw - 5;
        else if (crowd->m_textX - sw / 2 < 15)
            xNew = 15;
        else
            xNew = crowd->m_textX - sw / 2;
        if (crowd->m_textY > m_rc->m_height - 40)
            y2 = m_rc->m_height - 40;
        else if (crowd->m_textY < 40)
            y2 = 40;
        else
            y2 = crowd->m_textY;
        DrawFrameRow(m_rc, xNew, y2, (sw - 40) / 40, crowd->m_kind, 0xFFFFFFFF);
        crowdIt++;
    }
}

void CArcturusFrame::DrawCrowdText()
{
    int idx;
    int w;
    int x;
    int y;
    int sw;
    CSysexCrowd* crowd;
    int xNew;
    int y2;
    int minEdge;

    for (idx = 0; idx < 6 && !noah::dialogue::hideMessageBox(); idx++)
    {
        w = GetStringWidth(m_crowdText[idx].c_str()) + 40;
        if (m_crowdTime[idx] > 0)
        {
            switch (idx)
            {
            case 0:
                x = m_rc->m_width * 50 / 640;
                y = m_rc->m_height * 50 / 480;
                break;
            case 1:
                x = m_rc->m_halfWidth - w / 2;
                y = m_rc->m_height * 50 / 480;
                break;
            case 2:
                x = m_rc->m_width - m_rc->m_width * 50 / 640 - w;
                y = m_rc->m_height * 50 / 480;
                break;
            case 3:
                x = m_rc->m_width * 50 / 640;
                y = m_rc->m_height * 350 / 480;
                break;
            case 4:
                x = m_rc->m_halfWidth - w / 2;
                y = m_rc->m_height * 350 / 480;
                break;
            case 5:
                x = m_rc->m_width - m_rc->m_width * 50 / 640 - w;
                y = m_rc->m_height * 350 / 480;
                break;
            }
            m_rc->DrawStringInv(x, y - 19, m_crowdText[idx].c_str(), 0, 255, 255, 255);
        }
    }

    std::list<CSysexCrowd*>::iterator crowdIt = m_crowds.begin();
    while (crowdIt != m_crowds.end() && !noah::dialogue::hideMessageBox())
    {
        crowd = *crowdIt;
        minEdge = m_rc->m_width * 20 / 640;
        sw = GetStringWidth(crowd->m_text.c_str()) + 40;
        if (crowd->m_textX - sw / 2 > m_rc->m_width - sw - 5)
            xNew = m_rc->m_width - sw - 5;
        else if (crowd->m_textX - sw / 2 < 15)
            xNew = 15;
        else
            xNew = crowd->m_textX - sw / 2;
        if (crowd->m_textY > m_rc->m_height - 40)
            y2 = m_rc->m_height - 40;
        else if (crowd->m_textY < 40)
            y2 = 40;
        else
            y2 = crowd->m_textY;
        m_rc->DrawStringInv(xNew, y2 - 19, crowd->m_text.c_str(), 0, 255, 255, 255);
        crowdIt++;
    }
}

void CArcturusFrame::DrawCompass()
{
    int show = 0;
    int compass = 0;
    int needle = 0;
    int goal = 0;

    if (m_messageState > 0
        && ((m_messageState != 5 && m_messageState != 4) || m_messageLine != 0)
        && m_game.m_state != 8
        && !noah::dialogue::hideMessageBox())
    {
        DrawMessageFrame(m_rc, m_rc->m_halfWidth - 300, m_rc->m_height - 100,
                         14, 5, m_messageStyle, 0xCCFFFFFF);
    }

    if (m_headerTimer != 0 && m_game.m_state != 8 && !noah::dialogue::hideMessageBox())
    {
        DrawFrameRow(m_rc,
                     m_rc->m_width / 2 - GetStringWidth(m_headerText.c_str()) / 40 * 20 - 20,
                     m_headerFlag * 100 + 53,
                     GetStringWidth(m_headerText.c_str()) / 40, 0, 0xFFFFFFFF);
    }

    if (!m_message.empty() && m_game.m_state != 8 && !noah::dialogue::hideMessageBox())
    {
        DrawFrameRow(m_rc,
                     m_rc->m_width / 2 - GetStringWidth(m_message.c_str()) / 40 * 20 - 20,
                     153,
                     GetStringWidth(m_message.c_str()) / 40, 0, 0xFFFFFFFF);
    }

    if (g_compassAlpha != 0.0f && m_game.m_state != 8)
    {
#if defined(ARC_FAMILY_2001)
        // The 2001 family draws with DrawAct, not DrawAct2.
        m_rc->DrawAct(65, 141,
                      (CActRes*)GetResMgr()->Get("system\\news.act"),
                      (CSprRes*)GetResMgr()->Get("system\\news.spr"),
                      2, 0, g_compassAlpha, 0, 0xFFFFFFFF, 1);
#else
        m_rc->DrawAct2(65, 141,
                       (CActRes*)GetResMgr()->Get("system\\news.act"),
                       (CSprRes*)GetResMgr()->Get("system\\news.spr"),
                       2, 0, g_compassAlpha, 0, 0xFFFFFFFF, 1);
#endif
    }

    if (m_compassOn && (m_game.m_state == 0 || m_game.m_state == 8)
        && m_game.m_fade == 0)
    {
        CArcturusView* view = (CArcturusView*)m_view;
        if (view->m_keyLock == 0)
        {
            CArcturusContext* world = (CArcturusContext*)m_context;
            if (m_compassChoice == -1)
            {
                needle = (int)(view->GetYaw()
                               - ((CPlayer*)world->m_focus)->m_facing + 180.0f);
                while (needle < 0)
                    needle += 360;
                while (needle >= 360)
                    needle -= 360;
            }
            else
            {
                CArcturusContext* ctx = (CArcturusContext*)m_context;
                float x = ctx->m_focus->m_pos.x;
                float z = ctx->m_focus->m_pos.z;
                needle = (int)(RadToDeg((float)atan2(
                                   m_records[m_compassChoice].m_00 - x,
                                   m_records[m_compassChoice].m_04 - z))
                               + view->GetYaw());
                while (needle < 0)
                    needle += 360;
                while (needle >= 360)
                    needle -= 360;
                if (abs((int)(m_records[m_compassChoice].m_00 - x))
                    + abs((int)(m_records[m_compassChoice].m_04 - z)) < 20)
                    goal = 1;
            }
            compass = (int)(view->GetYaw() + m_compassAngle);
            while (compass >= 360)
                compass -= 360;
            while (compass < 0)
                compass += 360;
            show = 1;
        }
    }

    if (g_compassAlpha != 0.0f)
    {
#if defined(ARC_FAMILY_2001)
        // The 2001 family draws at x = 64; the DVD has 96.
        m_rc->DrawAct(64, 64,
                      (CActRes*)GetResMgr()->Get("system\\news.act"),
                      (CSprRes*)GetResMgr()->Get("system\\news.spr"),
                      0, 0, g_compassAlpha, compass, 0xFFFFFFFF, 1);
#else
        m_rc->DrawAct(96, 64,
                      (CActRes*)GetResMgr()->Get("system\\news.act"),
                      (CSprRes*)GetResMgr()->Get("system\\news.spr"),
                      0, 0, g_compassAlpha, compass, 0xFFFFFFFF, 1);
#endif
        if (m_game.m_state != 8 && !goal)
        {
#if defined(ARC_FAMILY_2001)
            // The 2001 family draws at x = 64; the DVD has 96.
            m_rc->DrawAct(64, 64,
                          (CActRes*)GetResMgr()->Get("system\\news.act"),
                          (CSprRes*)GetResMgr()->Get("system\\news.spr"),
                          1, 0, g_compassAlpha, needle, 0xFFFFFFFF, 1);
#else
            m_rc->DrawAct(96, 64,
                          (CActRes*)GetResMgr()->Get("system\\news.act"),
                          (CSprRes*)GetResMgr()->Get("system\\news.spr"),
                          1, 0, g_compassAlpha, needle, 0xFFFFFFFF, 1);
#endif
        }
    }

    if (show)
    {
        g_compassAlpha += 0.05f;
        if (g_compassAlpha > 1.0f)
            g_compassAlpha = 1.0f;
    }
    else
    {
        g_compassAlpha -= 0.05f;
        if (g_compassAlpha < 0.0f)
            g_compassAlpha = 0.0f;
    }

    if (m_choiceCount != 0)
    {
        for (int i = 0; i < m_choiceCount; i++)
        {
            if (m_choiceWidth < GetStringWidth(m_choiceText[i].c_str()))
                m_choiceWidth = GetStringWidth(m_choiceText[i].c_str());
        }
        if (m_game.m_state != 8)
        {
            DrawMessageFrame(m_rc, m_choiceLeft, m_choiceTop + 20,
                             m_choiceWidth / 40, m_choiceCount, 0, 0xCCFFFFFF);
        }
    }

    if (g_debugOverlay)
    {
        if (g_frameDelta)
        {
            sprintf(g_debugText, "%.2f FPS  %.2f Percent",
                    1000.0f / g_frameDelta,
                    (float)g_framesDrawn / (g_framesDrawn + g_framesSkipped) * 100.0f);
            DrawFontText(m_rc, 20, 40, g_debugText, 0);
        }
        sprintf(g_debugText, "%3d Resource Object in Memory",
                GetResMgr()->GetLoadedCount());
        DrawFontText(m_rc, 320, 40, g_debugText, 0);
        sprintf(g_debugText, "%3d Textures    %8d Byte in Memory",
                g_textures.GetCount0() + g_textures.GetCount1(),
                g_textures.GetBytes());
        DrawFontText(m_rc, 320, 52, g_debugText, 0);
        sprintf(g_debugText, "%3d TgaTextures %8d Byte in Memory",
                g_tgaTextures.GetLoadedCount(), g_tgaTextures.GetBytes());
        DrawFontText(m_rc, 320, 64, g_debugText, 0);
        sprintf(g_debugText, "%3d Faces Per Frames", g_facesDrawn);
        DrawFontText(m_rc, 320, 76, g_debugText, 0);
        if (((CArcturusContext*)m_context)->m_focus)
        {
            CVector pos = ((CArcturusContext*)m_context)->m_focus->m_pos;
            sprintf(g_debugText, "Player Pos %.2f %.2f %.2f", pos.x, pos.y, pos.z);
            DrawFontText(m_rc, 320, 100, g_debugText, 0);
        }
        if (m_fxMode == 2)
        {
            sprintf(g_debugText, "sysexVilNameFlag %d", m_vilStyle);
            DrawFontText(m_rc, 320, 112, g_debugText, 0);
        }
    }
}

void CArcturusFrame::DrawBattleCaption()
{
    if (m_compassOn && g_compassAlpha > 0.8f
        && (m_game.m_state == 0 || m_game.m_state == 8) && m_game.m_fade == 0)
    {
        CArcturusView* view = (CArcturusView*)m_view;
        if (view->m_keyLock == 0)
        {
            if (m_compassChoice != -1)
            {
#if defined(ARC_FAMILY_2001)
                // The 2001 family draws at x = 64 - width / 2, the same x as
                // the "direction of travel" text.
                m_rc->DrawStringInv(
                    64 - GetStringWidth(m_records[m_compassChoice].m_text.c_str()) / 2, 133,
                    m_records[m_compassChoice].m_text.c_str(), 0, 255, 255, 255);
#else
                m_rc->DrawStringInv(
                    96 - GetStringWidth(m_records[m_compassChoice].m_text.c_str()) / 2, 133,
                    m_records[m_compassChoice].m_text.c_str(), 0, 255, 255, 255);
#endif
            }
            else if (g_session.IsOverweight())
            {
                // "over the carrying limit"
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate, and draws at x = 64 - width / 2.
                m_rc->DrawStringInv(
                    64 - GetStringWidth(E3_TEXT("\xbc\xd2\xc1\xf6\xb7\xae\xc3\xca\xb0\xfa", "<Vol.Limited>")) / 2, 133,
                    E3_TEXT("\xbc\xd2\xc1\xf6\xb7\xae\xc3\xca\xb0\xfa", "<Vol.Limited>"), 0, 255, 255, 255);
#else
                m_rc->DrawStringInv(
                    96 - GetStringWidth(Translate("\xbc\xd2\xc1\xf6\xb7\xae\xc3\xca\xb0\xfa")) / 2, 133,
                    Translate("\xbc\xd2\xc1\xf6\xb7\xae\xc3\xca\xb0\xfa"), 0, 255, 255, 255);
#endif
            }
            else
            {
                // "direction of travel"
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate, and draws at x = 64 - width / 2.
                m_rc->DrawStringInv(
                    64 - GetStringWidth(E3_TEXT("\xc0\xcc\xb5\xbf\xb9\xe6\xc7\xe2", "Moving Point")) / 2, 133,
                    E3_TEXT("\xc0\xcc\xb5\xbf\xb9\xe6\xc7\xe2", "Moving Point"), 0, 255, 255, 255);
#else
                m_rc->DrawStringInv(
                    96 - GetStringWidth(Translate("\xc0\xcc\xb5\xbf\xb9\xe6\xc7\xe2")) / 2, 133,
                    Translate("\xc0\xcc\xb5\xbf\xb9\xe6\xc7\xe2"), 0, 255, 255, 255);
#endif
            }
        }
    }

    if (m_headerTimer != 0 && !noah::dialogue::hideMessageBox())
    {
        m_rc->DrawStringInv((m_rc->m_width - GetStringWidth(m_headerText.c_str())) / 2,
                            m_headerFlag * 100 + 40, m_headerText.c_str(), 0, 255, 255, 255);
    }

    if (!m_message.empty() && !noah::dialogue::hideMessageBox())
    {
        if (m_980 != -1)
        {
            char name[80];
            m_rc->DrawStringInv((m_rc->m_width - GetStringWidth(m_message.c_str())) / 2 + 15,
                                135, m_message.c_str(), 0, 255, 255, 255);
            sprintf(name, "%s", g_itemTable.m_items[m_980]->m_sprite.c_str());
            m_rc->DrawBitmap((m_rc->m_width - GetStringWidth(m_message.c_str())) / 2 - 10,
                             135, (CBitmapRes*)GetResMgr()->Get(name), 1);
        }
        else
        {
            m_rc->DrawStringInv((m_rc->m_width - GetStringWidth(m_message.c_str())) / 2,
                                135, m_message.c_str(), 0, 255, 255, 255);
        }
    }

    if (m_messageState > 1 && m_messageState != 4 && !noah::dialogue::hideMessageBox())
    {
        if (!m_portrait.empty())
        {
            CBitmapRes* face = dynamic_cast<CBitmapRes*>(GetResMgr()->Get(m_portrait));
            m_rc->DrawBitmap(m_rc->m_width - 320, m_rc->m_height - 480, face, 1);
        }
        if (m_messageState == 3 || m_messageState == 6)
        {
            for (int i = 0; i < 5; i++)
            {
                m_rc->DrawStringInv(m_rc->m_halfWidth - 289,
                                    m_rc->m_height - 117 - m_messageTimer * 2 + i * 20 + 1,
                                    m_messageLines[i].c_str(), 1, 255, 255, 255);
            }
        }
        else
        {
            for (int i = 0; i <= m_messageLine; i++)
            {
                m_rc->DrawStringInv(m_rc->m_halfWidth - 289, m_rc->m_height - 116 + i * 20,
                                    m_messageLines[i].c_str(), 1, 255, 255, 255);
            }
        }
    }

    if (m_choiceCount != 0)
    {
        for (int i = 0; i < m_choiceCount; i++)
        {
            if (i == m_choice)
            {
                m_rc->DrawString(m_choiceLeft + 5, m_choiceTop + 3 + i * 20,
                                 (std::string("&r") + m_choiceText[i]).c_str(),
                                 0, 255, 255, 255);
            }
            else
            {
                m_rc->DrawStringInv(m_choiceLeft + 5, m_choiceTop + 3 + i * 20,
                                    m_choiceText[i].c_str(), 0, 255, 255, 255);
            }
        }
    }
}

// Slot 6: the frame's message handler. Message 0 starts a battle: `b` is the line of the
// battle set in the world script, `c` the line of its event script.
// The others come from the battle objects and the battle UI.
void CArcturusFrame::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg)
    {
    case 0:
    {
        // BUG-BATTLE-032: a second field enemy touching the player in the same frame overwrites the saved field music.
        if (m_game.m_nextState == 2 || m_game.m_state == 2)
            break;
        if (b == -1)
        {
            ShowError("Battle Set Not Defined");
            break;
        }
        CArcturusActor* actor = (CArcturusActor*)sender;
        m_game.m_centerX = actor->m_destX;
        m_game.m_centerZ = actor->m_destZ;
        m_game.m_battleKind = a;
        m_eventStart = c;
        ((CArcturusView*)GetView())->SavePose();
        m_prevState = m_game.m_state;
        m_game.m_nextState = 2;
        m_game.m_menuActor = NULL;
        m_game.m_actingMember = NULL;
        m_game.m_target = NULL;
        m_game.m_lastTarget = NULL;
        m_game.m_turnMember = NULL;
        m_4C4 = 0;
        // BUG-GFX-019: reset cursor cell to the -1 "no cursor" sentinel.
        m_cursorZ = -1;
        m_cursorX = -1;
        m_4CC = 0;
        m_4C8 = 0;
        m_4D0 = 0;
        m_4D4 = 0;
        m_4D8 = 0;
        m_comboHits = 0;
        m_comboTimer = 0;
        m_comboShown = 0;
        m_eventResume = -1;
        m_action = -1;
        m_eventRunning = 0;
        m_noEvent = 1;
        m_targetKind = -1;
        m_actionId = -1;
        m_game.m_phaseStep = 0;
        m_game.m_keyHeld = 0;
        m_game.m_effectActor = NULL;
        m_52C = 0;
        BuildTargets(0);
        m_4DC = 0;
        m_4E0 = 0;
        m_4E4 = 0;
        m_4E8 = 0;
        m_4F8 = 0;
        m_4FC = 0;
        m_500 = 0;
        while (m_ifStack.size())
            m_ifStack.pop();
        while (m_eventStack.size())
            m_eventStack.pop();
        m_game.m_fieldSize = 120.0f;
        {
            int curLine = b;
            CTokenizer tok;
            CTextRes* script = (CTextRes*)GetWorld()->m_script;
            m_tables.m_randomCount = 0;
            m_tables.m_battleType = -1;
            m_tables.m_enemyCount = 0;
            m_tables.m_itemCount = 0;
            m_tables.m_neverFleeMsg.erase(m_tables.m_neverFleeMsg.begin(),
                                          m_tables.m_neverFleeMsg.end());
            m_battleMusic = -1;
            m_fieldMusicGroup = g_musicGroup;
            m_fieldMusicTrack = g_musicTrack;
            int zero = 0;
            int intruder = 0;
            int loc = 0;
            while (1)
            {
                tok.Split(script->GetLine(curLine));
                tok.ToLower();
                if (tok.size())
                {
                    if (tok[0] == "enemy")
                    {
                        if (m_tables.m_enemyCount >= 6)
                        {
                            curLine++;
                            continue;
                        }
                        // "\xc0\xfb \xb9\xe8\xc4\xa1\xbc\xbc\xc6\xae \xb9\xae\xb9\xfd \xbf\xc0\xb7\xf9" = enemy set syntax error
                        if (tok.size() != 3)
                            ShowError("\xc0\xfb \xb9\xe8\xc4\xa1\xbc\xbc\xc6\xae \xb9\xae\xb9\xfd \xbf\xc0\xb7\xf9");
                        m_tables.m_enemyName[m_tables.m_enemyCount] = tok[1];
                        m_tables.m_enemyModel[m_tables.m_enemyCount] = tok[2];
                        m_tables.m_enemyCount++;
                    }
                    else if (tok[0] == "position")
                    {
                        // BUG-BATTLE-036: battle set lines past the table sizes write past the arrays.
                        if (loc < 10)
                        {
                            m_tables.m_positions[loc].Set((float)atoi(tok[1].c_str()), 0,
                                                          (float)atoi(tok[2].c_str()));
                            loc++;
                        }
                    }
                    else if (tok[0] == "randomenemy")
                    {
                        if (tok.size() == 3)
                        {
                            // BUG-BATTLE-036: battle set lines past the table sizes write past the arrays.
                            if (m_tables.m_randomCount < 10)
                            {
                                m_tables.m_randomEnemy[m_tables.m_randomCount] = tok[1];
                                m_tables.m_randomWeight[m_tables.m_randomCount] = atoi(tok[2].c_str());
                                m_tables.m_randomCount++;
                            }
                        }
                        else
                            ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9 randomenemy");  // syntax error
                    }
                    else if (tok[0] == "battletype")
                    {
                        m_tables.m_battleType = atoi(tok[1].c_str());
                        if (m_tables.m_battleType == 0 || m_tables.m_battleType == 2)
                        {
                            if (tok.size() == 4)
                            {
                                m_tables.m_typeArg1 = atoi(tok[2].c_str());
                                m_tables.m_typeArg2 = atoi(tok[3].c_str());
                            }
                            else
                                ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9 battletype");
                            if (m_tables.m_battleType == 2)
                            {
                                m_game.m_centerX = ((CArcturusContext*)m_context)->m_focus->m_pos.x;
                                m_game.m_centerZ = ((CArcturusContext*)m_context)->m_focus->m_pos.z;
                            }
                        }
                    }
                    else if (tok[0] == "intrudeenemy")
                    {
                        if (tok.size() != 3)
                            ShowError("\xc0\xfb \xb9\xe8\xc4\xa1\xbc\xbc\xc6\xae \xb9\xae\xb9\xfd \xbf\xc0\xb7\xf9");
                        // BUG-BATTLE-036: battle set lines past the table sizes write past the arrays.
                        if (intruder < 6)
                        {
                            m_tables.m_enemyName[intruder] = tok[1];
                            m_tables.m_enemyModel[intruder] = tok[2];
                            intruder++;
                        }
                    }
                    else if (tok[0] == "intrudeplayer")
                    {
                    }
                    else if (tok[0] == "item")
                    {
                        int rate = 100;
                        if (tok.size() == 3)
                            rate = tok.GetInt(2);
                        // BUG-BATTLE-036: battle set lines past the table sizes write past the arrays.
                        if (m_tables.m_itemCount < 10)
                        {
                            m_tables.m_itemName[m_tables.m_itemCount] = tok[1];
                            m_tables.m_itemRate[m_tables.m_itemCount] = rate;
                            m_tables.m_itemCount++;
                        }
                    }
                    else if (tok[0] == "battleregion")
                    {
                        m_game.m_fieldSize = atof(tok[1].c_str());
                    }
                    else if (tok[0] == "neverfleemsg")
                    {
                        std::string msg;
                        for (int i = 0; i < tok.size() - 1; i++)
                            msg += tok[i + 1];
                        m_tables.m_neverFleeMsg.push_back(msg);
                    }
                    else if (tok[0] == "btlmusic")
                    {
                        m_battleMusic = atoi(tok[1].c_str());
                    }
                    else if (tok[0] == "return")
                    {
                        // "battletype\xc0\xbb \xc1\xa4\xc7\xcf\xbd\xc3\xbf\xc0" = set the battletype
                        if (m_tables.m_battleType == -1)
                            ShowError("battletype\xc0\xbb \xc1\xa4\xc7\xcf\xbd\xc3\xbf\xc0");
                        // = set 10 placement positions (position x z)
                        if (loc != 10 && m_tables.m_battleType == 1)
                            ShowError("\xb9\xe8\xc6\xb2\xbe\xd7\xc5\xcd\xc0\xa7\xc4\xa1 10\xb0\xf7\xc0\xbb \xc1\xa4\xc7\xcf\xbd\xc3\xbf\xc0(position x z)");
                        break;
                    }
                    else
                    {
                        ShowError("unknown battle set");
                        ShowError(tok[0].c_str());
                        break;
                    }
                }
                curLine++;
            }
            // "\xc0\xfb\xb0\xb9\xbc\xf6\xb0\xa1 0 \xc0\xd4\xb4\xcf\xb4\xd9." = the enemy count is 0.
            if (m_tables.m_enemyCount == 0)
                ShowError("\xc0\xfb\xb0\xb9\xbc\xf6\xb0\xa1 0 \xc0\xd4\xb4\xcf\xb4\xd9.");
            // Checked only after the lines are read (bug).
            // "\xbe\xc6\xc0\xcc\xc5\xdb \xb0\xb9\xbc\xf6 \xc3\xca\xb0\xfa" = too many items
            if (m_tables.m_itemCount > 10)
                ShowError("\xbe\xc6\xc0\xcc\xc5\xdb \xb0\xb9\xbc\xf6 \xc3\xca\xb0\xfa");
            if (m_battleMusic == -1)
                PlayMusic(g_musicGroup, 8);
            else if (m_battleMusic == 0)
            {
            }
            else
                PlayMusic(g_musicGroup, m_battleMusic);
            g_battleTotals.Reset();
        }
        break;
    }
    case 9:
        // A party member's gauge is full.
        if (m_eventRunning)
            break;
        if (b == 1)
        {
            ((CArcturusView*)GetView())->m_follow = NULL;
            CBattlePlayer* member = (CBattlePlayer*)sender;
            if (m_game.m_keyHeld)
                member->m_char->m_tactic = 0;
            if (member->m_char->m_tactic == 0 && (member->m_char->m_status & 8) == 0)
            {
                if (!g_session.IsEnemyStanding())
                    break;
                m_game.m_actingMember = (CBattleActor*)sender;
                m_game.m_menuActor = (CBattleActor*)sender;
                m_game.m_turnMember = (CBattleActor*)sender;
                m_game.m_battleView = 1;
                int nId = g_session.m_party[a];
                int menu = member->m_menuId;
                // "\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)" = special attack, "\xb0\xf8\xb0\xdd(A)" = attack
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate: the literals go
                // straight into ReplaceRow.
                if (((CBattlePlayer*)sender)->m_char->m_gauge == 100)
                    g_menuTable.ReplaceRow(menu, E3_TEXT("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)", "Deadly Blow (A)"), 'A', 0, 0, -1);
                else
                    g_menuTable.ReplaceRow(menu, E3_TEXT("\xb0\xf8\xb0\xdd(A)", "Attack (A)"), 'A', 0, 0, -1);
#else
                if (((CBattlePlayer*)sender)->m_char->m_gauge == 100)
                    g_menuTable.ReplaceRow(menu, Translate("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1);
                else
                    g_menuTable.ReplaceRow(menu, Translate("\xb0\xf8\xb0\xdd(A)"), 'A', 0, 0, -1);
#endif
                g_battleDesk.OpenMenu(menu);
            }
            else
            {
                if (!g_session.IsEnemyStanding())
                    break;
                RunDecision(a, b);
                m_game.m_actingMember = (CBattleActor*)sender;
                m_game.m_turnMember = (CBattleActor*)sender;
            }
        }
        else
        {
            CBattleActor* enemy = (CBattleActor*)sender;
            RunDecision(a, b);
        }
        break;
    case 2:
        m_4C4 = a;
        break;
    case 3:
        m_headerText = std::string((const char*)a);
        m_headerTimer = 120;
        break;
    case 10:
        m_game.m_actingMember = (CBattleActor*)sender;
        m_game.m_battleView = 7;
        m_game.m_phaseArg = a;
        m_game.m_phaseStep = 0;
        break;
    case 4:
        m_4D0 = a;
        m_4D4 = b;
        m_4D8 = c;
        break;
    case 13:
        if (!m_4DC)
        {
            m_4DC = 1;
            m_4E4 = 0;
        }
        else
        {
            m_4E0 = 1;
            m_4E8 = 0;
        }
        m_4EC = a;
        m_4F0 = b;
        switch (c)
        {
        case 0:
            m_4F4 = 0x30F0F68A;
            break;
        case 1:
            m_4F4 = 0x30AF1418;
            break;
        case 2:
            m_4F4 = 0x30B7FC24;
            break;
        case 3:
            m_4F4 = 0x1012246D;
            break;
        default:
            m_4F4 = 0x30FFFFFF;
            break;
        }
        break;
    case 14:
        m_4F8 = 1;
        m_4FC = 0;
        m_500 = a;
        break;
    case 11:
        // The next party member joins the battle.
        if (g_session.m_battlePartyCount < g_session.m_partySize)
        {
            int slot = g_session.m_battlePartyCount;
            if (g_session.m_chars[g_session.m_party[slot]].m_status & 0x80)
            {
                if (slot == g_session.m_partySize - 1)
                    break;
                slot++;
                if (g_session.m_chars[g_session.m_party[slot]].m_status & 0x80)
                    break;
            }
            std::string& mdl = g_session.m_chars[g_session.m_party[slot]].m_engName;
            CCharRecord& rec = g_session.m_chars[g_session.m_party[slot]];
            CBattleActor* player = GetWorld()->IntrudePlayer(mdl);
            if (player)
            {
                player->FaceTo(m_game.m_centerX, m_game.m_centerZ);
                player->m_destX = m_game.m_centerX;
                player->m_destZ = m_game.m_centerZ;
                player->m_pos.x = m_game.m_centerX;
                player->m_pos.z = m_game.m_centerZ;
                player->m_pos.y = GetWorld()->GetGroundHeight(&player->m_pos);
#if defined(ARC_RELEASE_ROTP)
                // RotP at 0x49F0E3: (int)(m_eventRunning == 0) so
                // /Od emits xor eax,eax then sete al. At 0x49F144:
                // rec.m_name + " " + string(Translate(joins)); no
                // GetName and no Translate on the character name.
                player->m_battleOn = (int)(m_eventRunning == 0);
                ((CArcturusView*)GetView())->m_follow = player;
                m_headerText = rec.m_name + " "
                             + std::string(Translate("\xb3\xad\xc0\xd4!!"));
#else
                player->m_battleOn = m_eventRunning == 0;
                ((CArcturusView*)GetView())->m_follow = player;
#if defined(ARC_RELEASE_CHINA)
                // China: the same
                // text, with no local and no GetName: the call goes straight
                // to the name's c_str.
                m_headerText = std::string(Translate(rec.m_name.c_str())) + " "
                             + std::string(Translate("\xb3\xad\xc0\xd4!!"));
#elif defined(ARC_FAMILY_2001)
                // The 2001 family joins rec.m_name and the literal
                // " \xb3\xad\xc0\xd4!!" (with a leading space)
                // with no Translate, then assigns into m_headerText.
                m_headerText = rec.m_name + E3_TEXT(" \xb3\xad\xc0\xd4!!", " Intrusion!!");
#else
                const char* name = rec.GetName();
                // "\xb3\xad\xc0\xd4!!" = joins the fight!!
                m_headerText = std::string(Translate(name)) + " "
                             + std::string(Translate("\xb3\xad\xc0\xd4!!"));
#endif
#endif
                m_headerTimer = 120;
            }
        }
        break;
    case 12:
        if (m_game.m_effectActor)
            m_game.m_effectActor->SpawnEffect(a);
        break;
    case 5:
        m_comboHits++;
        m_comboTimer = a;
        break;
    case 6:
        DoCommand(a, b);
        break;
    case 7:
        g_session.Unequip(m_game.m_menuActor->m_slot, a);
        break;
    default:
        C3dFrame::Message(sender, msg, a, b, 0);
        break;
    }
}

// Run the `setweather` weather once per frame.
// Rain moves the screen-space drops; snow adds m_snowFlakes
// particles around the player.
void CArcturusFrame::UpdateWeather()
{
    if (!m_weather)
        return;
    CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
    switch (m_weather)
    {
    case 1:
    {
        std::list<CRainDrop>::iterator it = m_rain.begin();
        while (it != m_rain.end())
        {
            int r = Rand(5);
            if (it->y == it->prevY)
            {
                it->landY = 0;
                it->prevY = 0;
                it->y = 0;
            }
            if (it->landY == 0)
            {
                it->x = Rand(m_rc->m_width + 60) - 30;
                it->y = 1;
                it->landY = m_rc->m_height / 5 * r + Rand(m_rc->m_height / 5);
            }
            else
            {
                it->prevX = it->x;
                it->prevY = it->y;
                if (it->landY > it->y)
                {
                    float dx = (r * m_rainSpeed + 5) * sin(DegToRad(m_rainTilt))
                             * cos(DegToRad(((C3dView*)GetView())->GetYaw() - m_rainWind));
                    it->y = it->y + (r * m_rainSpeed + 5);
                    it->x = it->x + dx;
                }
                else
                    it->y = it->prevY;
            }
            it++;
        }
        break;
    }
    case 2:
        for (int i = 0; i < m_snowFlakes; i++)
        {
            CParticleEffect* p = new CParticleEffect;
            p->m_pos.x = (m_snowAtCamera ? ((C3dView*)GetView())->GetTarget().x
                                         : ctx->m_focus->m_pos.x) + Rand(400) - 200.0f;
            p->m_pos.y = -150.0f;
            p->m_pos.z = (m_snowAtCamera ? ((C3dView*)GetView())->GetTarget().z
                                         : ctx->m_focus->m_pos.z) + Rand(400) - 200.0f;
            p->m_vel.x = 0;
            p->m_vel.y = m_snowFall * 0.1f;
            p->m_vel.z = 0;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p->m_texture = "\xb4\xab.tga";    // nu, "snow"
#else
            p->m_texture = "nu.tga";    // nu, "snow"
#endif
            p->m_angle = 0;
            p->m_type = 5;
            p->m_width = 4;
            p->m_height = 4;
            p->m_128 = 3;
            p->m_owner = 0;
            ctx->m_effects.push_front(p);
        }
        break;
    }
}

// Draw the rain of `setweather 1`:
// one grey line per drop, brighter for drops that land lower, and a short
// splash on the landing frame.
void CArcturusFrame::DrawWeather(CRC* rc)
{
    if (m_weather != 1)
        return;
    std::list<CRainDrop>::iterator it = m_rain.begin();
    while (it != m_rain.end())
    {
        int band = it->landY / (rc->m_height / 5);
        // Grouped as (band + 10) / 20 first: the 2001 family's /O2 build keeps two
        // multiplies (by 0.05, then by -255.0),
        // which `(band + 10) / 20.0f * 255.0f` would fold into one.
        int bright = 255.0f * ((band + 10) / 20.0f);
        DWORD colour = 0xDD000000 + (bright << 16) + (bright << 8) + bright;
        if (it->y == it->prevY && it->y != 0)
            rc->DrawLine(it->x - 2, it->y, it->x + 2, it->y, colour);
        else
            rc->DrawLine(it->prevX, it->prevY, it->x, it->y, colour);
        it++;
    }
}

// `setweather` word 1.
void CArcturusFrame::SetWeather(int mode)
{
    m_weather = mode;
}

// The screenshot key F9. The number goes up
// with every name tried, so it keeps counting from the last shot.
void CRC::CheckScreenshotKey()
{
    static bool s_wasDown = false;
    bool down = IsActionDown(ACTION_SCREENSHOT) != 0;
    if (down && !s_wasDown)
    {
        mkdir("screenshot");
        while (1)
        {
            char path[MAX_PATH];
            sprintf(path, "screenshot\\screen%05d.bmp", g_screenshotNo++);
            if (access(path, 0))
            {
                SaveScreenshot(path);
                break;
            }
        }
    }
    s_wasDown = down;
}

// The screenshot key of the frame.
void CArcturusFrame::CheckScreenshot()
{
    m_rc->CheckScreenshotKey();
}

// The action-mode indicator in the top right corner while
// `actionmode 1` is on. It moves on one
// frame per drawn frame.
void CArcturusFrame::DrawActionMode()
{
    if (g_actionMode)
    {
        CActRes* act = (CActRes*)GetResMgr()->Get("system/Action_mode.act");
        CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/Action_mode.spr");
        int x = m_rc->m_width - 65;
        int y = 43;
        if (!noah::settings::redrawingBackground && g_actionModeTick++ >= 0)
        {
            g_actionModeTick = 0;
            g_actionModeFrame++;
            if (g_actionModeFrame > act->GetFrameCount(0) - 1)
                g_actionModeFrame = 0;
        }
        m_rc->DrawAct(x, y, act, spr, 0, g_actionModeFrame, 1.0f, 0, -1, 1);
    }
}

// The time-attack clock: the
// time left as M:SS in the bottom right corner, drawn right to left with
// the LCD digit frames 0-9 and the colon frame 10.
void CArcturusFrame::DrawTimeAttack()
{
    if (g_timeAttackOn)
    {
        CActRes* anim = (CActRes*)GetResMgr()->Get("system/LCD.act");
        CSprRes* spr = (CSprRes*)GetResMgr()->Get("system/LCD.spr");
        int x = m_rc->m_width - 20;
        int y = m_rc->m_height - 27;
        int pos = 0;
        int c = 0;
        std::string s;
        int left = g_timeAttackEnd - g_timeAttackStart;
        int seconds = left % 60;
        char tmp[36];
        itoa(seconds, tmp, 10);
        if (seconds < 10)
        {
            s = "0";
            s += tmp;
        }
        else
            s = tmp;
        for (c = s.size() - 1; c >= 0; c--)
        {
            int digit = s[c] - '0';
            if (digit >= 0 && digit <= 9)
            {
                m_rc->DrawAct(x + pos * 24, y, anim, spr, 0, digit, 1.0f, 0, -1, 1);
                pos--;
            }
        }
        m_rc->DrawAct(x + pos * 24, y, anim, spr, 0, 10, 1.0f, 0, -1, 1);
        pos--;
        int minutes = left / 60;
        itoa(minutes, tmp, 10);
        s = tmp;
        for (c = s.size() - 1; c >= 0; c--)
        {
            int digit = s[c] - '0';
            if (digit >= 0 && digit <= 9)
            {
                m_rc->DrawAct(x + pos * 24, y, anim, spr, 0, digit, 1.0f, 0, -1, 1);
                pos--;
            }
        }
    }
}

// The "insert disc" prompt of playcd: show disk<n>.bmp until CheckMusicDisc finds the disc. An action
// button, Enter or a click checks again; Escape asks whether to quit, and
// Yes goes back to the title screen.
void CArcturusFrame::AskDisc(int disc)
{
    char path[80];
    CRes* discBmp;
    int x;
    int y;

    StopMusic();
    wsprintfA(path, "disk%d.bmp", disc);
    discBmp = GetResMgr()->Get(path);
    g_dispBmp.Load((CBitmapRes*)discBmp);

    while (!g_quit)
    {
        x = g_mouse.GetX();
        y = g_mouse.GetY();
        if ((g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED ||
             g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED ||
             IsActionDown(ACTION_CONFIRM) ||
             g_mouse.GetLeftButton() == KEY_PRESSED) &&
            CheckMusicDisc(disc))
        {
            GetResMgr()->Free(discBmp);
            ResetFrameTimer();
            break;
        }
        if (IsActionDown(ACTION_CANCEL))
        {
            if (ConfirmQuit() == IDYES)
            {
                GetResMgr()->Free(discBmp);
                g_sceneManager.ChangeScene("title");
                ResetFrameTimer();
                break;
            }
            // The dialog replaced the picture; put it back.
            g_dispBmp.Load((CBitmapRes*)discBmp);
        }
        PumpMessages();
        g_mouse.Poll();
        g_pads.Update();
        g_dispBmp.Draw();
        if (m_rc->BeginScene())
        {
            DrawCursorAct8(m_rc, x, y);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
            m_rc->Unlock();
        if (!noah::settings::redrawingBackground)
        {
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Disc);
            m_rc->Present();
        }
    }
}

// The "quit the game?" picture with its two buttons.
// The world map has an identical copy and
// the title screen a slightly different one. It returns IDYES
// or IDNO. The button positions are in 640 x 480 picture pixels. A
// button press counts only after the action buttons have been let go, so
// the key that opened the dialog does not answer it.
struct CQuitButton
{
    int left;
    int top;
    int right;
    int bottom;
    int value;                      // 1 yes, 0 no
};

int CArcturusFrame::ConfirmQuit()
{
    CRes* quitRes = GetResMgr()->Get("quitgame.bmp");
    int oldFog = 0;
    g_dispBmp.Load((CBitmapRes*)quitRes);
    int choice = IDYES;
    int holding = 1;
    if (g_fogEnabled)
    {
        oldFog = 1;
        m_rc->SetFog(0);
    }
    CQuitButton buttons[2] =
    {
        { 446, 361, 489, 394, 1 },
        { 503, 363, 558, 391, 0 },
    };
    while (!g_quit)
    {
        int mx = g_mouse.GetX();
        int my = g_mouse.GetY();
        if (!holding && g_mouse.GetLeftButton() == 1)
        {
            int i;
            for (i = 0; i < sizeof(buttons) / sizeof(buttons[0]); i++)
            {
                if (buttons[i].left <= mx * 640 / m_rc->m_width &&
                    buttons[i].right >= mx * 640 / m_rc->m_width &&
                    buttons[i].top <= my * 480 / m_rc->m_height &&
                    buttons[i].bottom >= my * 480 / m_rc->m_height)
                    break;
            }
            if (i != 2)
            {
                GetResMgr()->Free(quitRes);
                ResetFrameTimer();
                choice = buttons[i].value;
                break;
            }
        }
        holding = (g_keyPad->GetButton(4) == 1 || g_keyPad->GetButton(5) == 1);
        PumpMessages();
        g_mouse.Poll();
        g_pads.Update();
        g_dispBmp.Draw();
        m_rc->ApplyFog();
        if (m_rc->BeginScene())
        {
            DrawCursor(m_rc, mx, my);
            m_rc->EndScene();
        }
        if (m_rc->Lock())
            m_rc->Unlock();
        if (!noah::settings::redrawingBackground)
        {
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Quit);
            m_rc->Present();
        }
    }
    m_rc->SetFog(oldFog);
    return choice ? IDYES : IDNO;
}

// The screen rectangles used for mouse picking.
CPickList g_pickList;

CPickList::~CPickList()
{
    Clear();
}

// delete every record and empty the list.
void CPickList::Clear()
{
    iterator it = begin();
    while (it != end())
    {
        delete *it;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        *it = 0;
#endif
        it++;
    }
    erase(begin(), end());
}

// The kind of the first rectangle that has (x, y) strictly
// inside it, with its object and model; 0 when there is none.
int CPickList::HitTest(int x, int y, CActor** actor, CActor** model)
{
    iterator it = begin();
    while (it != end())
    {
        CPickRect* rect = *it;
        if (x > rect->x0 && x < rect->x1 && y > rect->y0 && y < rect->y1)
        {
            *actor = rect->object;
            *model = rect->model;
            return rect->kind;
        }
        it++;
    }
    return 0;
}

void CPickList::Add(int x0, int x1, int y0, int y1, int kind, CActor* object)
{
    CPickRect* rect = new CPickRect;
    rect->x0 = min(x0, x1);
    rect->x1 = max(x0, x1);
    rect->y0 = y0;
    rect->y1 = y1;
    rect->kind = kind;
    rect->object = object;
    rect->model = 0;
    push_back(rect);
}

void CPickList::AddModel(int x0, int x1, int y0, int y1, int kind, CActor* model)
{
    CPickRect* rect = new CPickRect;
    rect->x0 = min(x0, x1);
    rect->x1 = max(x0, x1);
    rect->y0 = y0;
    rect->y1 = y1;
    rect->kind = kind;
    rect->model = model;
    rect->object = 0;
    push_back(rect);
}

void redrawTitleOptionsBackground(CTitleFrame* frame);
void redrawLogoBackground(CLogoFrame* frame);
void redrawPictureBackground(CRC* rc, bool disc);
void redrawWorldMapBackground(CWorldMapFrame* frame);

namespace noah {
namespace settings {

bool redrawNotedBackground()
{
    C3dFrame* frame = reinterpret_cast<C3dFrame*>(g_gameFrame);
    if (!frame || !frame->m_rc)
        return false;
    CArcturusFrame* game = reinterpret_cast<CArcturusFrame*>(g_gameFrame);
    CRC* rc = frame->m_rc;

    switch (backgroundScreen())
    {
    case BackgroundScreen::Field:
        game->UpdateField();
        return true;
    case BackgroundScreen::Menu:
        game->UpdateMenu();
        return true;
    case BackgroundScreen::Battle:
        game->UpdateBattle();
        return true;
    case BackgroundScreen::Results:
        game->UpdateResults();
        return true;
    case BackgroundScreen::Shop:
        game->UpdateShop();
        return true;
    case BackgroundScreen::System:
        game->UpdateSystemScreen();
        return true;
    case BackgroundScreen::Scenario:
        game->UpdateScenarioSelect();
        return true;
    case BackgroundScreen::GameOver:
        game->UpdateGameOver();
        return true;
    case BackgroundScreen::Macro:
        game->UpdateMacro();
        return true;
    case BackgroundScreen::Overview:
        game->UpdateOverview();
        return true;
    case BackgroundScreen::FieldFade:
    {
        float fade = 1.0f;
        if (game->m_7C4 < 50)
            fade = game->m_7C4 / 50.0f;
        if (game->m_7C4 > 250)
            fade = (300 - game->m_7C4) / 50.0f;
        if (fade < 0.0f)
            fade = 0.0f;
        if (fade > 1.0f)
            fade = 1.0f;
        fade = 1.0f - fade;
        g_dispBmp.Draw();
        if (rc->BeginScene())
        {
            RECT rect;
            rect.top = 0;
            rect.bottom = rc->m_height;
            rect.left = 0;
            rect.right = rc->m_width;
            DWORD colour = ((int)(fade * 255.0f) << 24) + 0xFFFFFF;
            rc->FillRect(&rect, colour, colour);
            rc->EndScene();
        }
        return true;
    }
    case BackgroundScreen::FieldWhite:
        if (rc->BeginScene())
        {
            RECT rect;
            rect.top = 0;
            rect.bottom = rc->m_height;
            rect.left = 0;
            rect.right = rc->m_width;
            rc->FillRect(&rect, 0xFFFFFFFF, 0xFFFFFFFF);
            rc->EndScene();
        }
        return true;
    case BackgroundScreen::Quit:
    case BackgroundScreen::TitleQuit:
    case BackgroundScreen::WorldMapQuit:
        redrawPictureBackground(rc, false);
        return true;
    case BackgroundScreen::Disc:
    case BackgroundScreen::TitleDisc:
        redrawPictureBackground(rc, true);
        return true;
    case BackgroundScreen::TitleMenu:
        reinterpret_cast<CTitleFrame*>(g_gameFrame)->UpdateMenuPage();
        return true;
    case BackgroundScreen::TitleLoad:
        reinterpret_cast<CTitleFrame*>(g_gameFrame)->UpdateLoadPage();
        return true;
    case BackgroundScreen::TitleOptions:
        redrawTitleOptionsBackground(reinterpret_cast<CTitleFrame*>(g_gameFrame));
        return true;
    case BackgroundScreen::Logo:
        redrawLogoBackground(reinterpret_cast<CLogoFrame*>(g_gameFrame));
        return true;
    case BackgroundScreen::WorldMap:
        redrawWorldMapBackground(reinterpret_cast<CWorldMapFrame*>(g_gameFrame));
        return true;
    case BackgroundScreen::None:
        break;
    }
    return false;
}

} // namespace settings
} // namespace noah
