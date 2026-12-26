// macro_frame.cpp - the RSA cutscene (game state 6) of CArcturusFrame.
//
// ChangeState(6) loads the .rsa macro and files every command
// line under its tick in m_schedule. Each frame, UpdateMacro runs the
// lines due at the current tick (one per frame), waits for the message
// window or a key when a line asks for it, moves the macro actors and
// draws the scene. StartMacro jumps to a tick: going back reloads the
// world and replays from the start, skipping the waits until the tick.

#include "Common.h"
#include "platform/dialogue_history.h"
#include "platform/settings.h"
#include "App.h"
// No <vfw.h> here. Its unreferenced `static DWORD
// dwICValue` still takes 4 nameless bytes at the start of this TU's .bss.
// The original has none: CMacroActor's registrar (0x14C bytes) is
// followed directly by g_dialogTime. AviPlayer.h's own HIC/PAVISTREAM stand-ins
// cover the types; the object code is unchanged.
#include "Actor.h"
#include "RC.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "AviDecal.h"
#include "ArcturusView.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "SceneManager.h"
#include "Actor2d.h"
#include "GameData.h"
#include "Controller.h"
#include "Input.h"
#include "Tokenizer.h"
#include "DispBmp.h"
#include "AviPlayer.h"
#include "Session.h"
#include "Wave.h"
#include "ArcturusActor.h"
#include "MacroActor.h"
#include "MacroRes.h"
#include "ResMgr.h"
#include "Scrap.h"
#include "Item.h"
#include "UI.h"
#include "UiHud.h"
#include <stdlib.h>


// The time a dialogue line replaced the previous one (the
// message window uses it to pace the new text). Declared in UiHud.h.
DWORD g_dialogTime = 0;

// Frames spent in cutscenes. Counted, never read.
static int s_frames = 0;

// Never written, so always "" (as in field_frame.cpp).
static char s_noSky[4] = "";

// Jump to tick `tick`. Going forward only sets the goal; UpdateMacro runs
// the lines without waiting until it is reached. Going back clears and
// reloads the world and starts the cutscene over.
void CArcturusFrame::StartMacro(int tick)
{
    if (tick < 0)
        tick = 0;
    m_startTick = tick;
    if (m_startTick < m_macroTick)
    {
        CContext* world = m_context;
        world->Clear();
        world->Load();
        CArcturusView* view = (CArcturusView*)m_view;
        m_980 = -1;
        m_7C4 = 0;
        m_messageState = 0;
        m_messageTimer = 0;
        m_messageLine = 0;
        m_headerTimer = 0;
        m_headerFlag = 0;
        m_choiceCount = 0;
        m_choice = 0;
        m_desktop = 0;
        m_7AC = 0;
        m_speaker = 0;
        m_speakerModel = 0;
        m_speakerZone = 0;
        ChangeState(6);
        ResetFrameTimer();
        g_mouse.Reset();
        view->SetYawNow(g_nextCameraAngle);
        view->m_keyLock = atoi(GetWorldValue("norotate").c_str());
        m_startTick = tick;
    }
}

void CArcturusFrame::UpdateMacro()
{
    if (!noah::settings::redrawingBackground)
    {
    if (IsActionDown(ACTION_CANCEL) && ConfirmQuit() == IDYES)
    {
        g_sceneManager.ChangeScene("title");
        return;
    }

    switch (m_macroState)
    {
    case 0:
        // The cutscene ends at tick length / 10 * 12.
        if (m_macroTick > m_macro->m_length / 10 * 12 && m_game.m_fade != 2)
        {
            ResetFrameTimer();
            GetWorld()->EndMacro();
            ChangeState(0);
            return;
        }
        // BUG-RSA-005: a record whose key is below the current tick stops the whole schedule.
        if (m_scheduleIt != m_schedule.end() && m_scheduleIt->first <= m_macroTick)
        {
            CTokenizer tok;
            tok.Tokenize(m_scheduleIt->second.m_text);
            // BUG-RSA-019: a record with zero words indexes tok[0] out of range.
            if (tok.size() == 0)
            {
                m_scheduleIt++;
                return;
            }
            std::string id = m_macro->m_channels[m_scheduleIt->second.m_channel].m_id;
            CMacroActor* who;
            if (!id.empty())
                who = GetWorld()->FindMacroActor(id);
            else
                who = NULL;

            if (tok[0] == "say" || tok[0] == "shout" || tok[0] == "ear"
                || tok[0] == "monologue")
            {
                if (tok[0] == "say")
                    m_messageStyle = 0;
                else if (tok[0] == "shout")
                    m_messageStyle = 1;
                else if (tok[0] == "monologue")
                    m_messageStyle = 2;
                else if (tok[0] == "ear")
                    // BUG-RSA-018: `ear` is drawn like `monologue`.
                    m_messageStyle = 3;
                else
                    m_messageStyle = 3;
                if (tok.size() > 2)
                    m_portrait = tok[2];
                else
                    m_portrait.erase();
                if (m_messageState == 0)
                    m_messageState = 1;
                else
                {
                    m_messageState = 2;
                    g_dialogTime = timeGetTime();
                }
                m_messageText = tok[1];
                noah::dialogue::remember(m_messageText, m_messageStyle, m_portrait, m_messageState == 1);
                // Every <%word%> in the line opens its diary scrap.
                int cnt = CountTags(m_messageText.c_str());
                for (int i = 0; i < cnt; i++)
                {
                    std::string tag = GetTag(m_messageText.c_str(), i);
                    // BUG-DIARY-001: an unknown <%keyword%> gives -1.
                    int num = g_scrapDict.Find(tag);
                    if (num >= 0 && g_session.m_scrapDiary[num] < 1)
                        g_session.SetScrap(num, 1);
                }
                m_messageChar = 0;
                m_messageTimer = 0;
                m_speaker = 0;
                m_speakerModel = 0;
                m_speakerZone = 0;
                m_macroState = 1;
            }
            else if (tok[0] == "wait")
            {
                m_macroState = 2;
                m_macroWait = 0;
            }
            else if (tok[0] == "close")
            {
                m_messageState = 4;
                m_messageTimer = 0;
                CloseMessage();
            }
            else if (tok[0] == "setmovetype")
            {
                if (who == NULL)
                    ShowError("setmovetype : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->m_lookMode = atoi(tok[1].c_str());
            }
            else if (tok[0] == "setspr")
            {
                if (who == NULL)
                    ShowError("setspr : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                {
                    std::string name = tok[1];
                    who->m_sprName = name.c_str();
                    name.replace(name.find("."), 4, ".act");
                    who->m_resName = name;
                    if (tok.size() > 2)
                    {
                        who->m_lookMode = 4;
                        if (tok.size() > 3)
#if defined(ARC_FAMILY_2001)
                        {
                            // The 2001 family reads the two words into
                            // locals first, the 4th word before the 3rd.
                            // With the call written as one expression the
                            // compiler does not reuse the size it just
                            // compared (sar / cmp 3 / ja) and the inline
                            // limit later in the function falls on
                            // different calls. The DVD build keeps the
                            // one expression: its code stores neither
                            // word in a local.
                            const char* c3 = tok[3].c_str();
                            const char* c2 = tok[2].c_str();
                            who->Message(0, 0x14, atoi(c2), atoi(c3), 0);
                        }
#else
                            who->Message(0, 0x14, atoi(tok[2].c_str()), atoi(tok[3].c_str()), 0);
#endif
                        else
                            who->Message(0, 0x13, atoi(tok[2].c_str()), 0, 0);
                    }
                }
            }
            else if (tok[0] == "getitem")
            {
                int count = 1;
#ifdef ARC_FAMILY_2001
                // The 2001 family puts the line's own item word into the
                // message, uses the Korean texts as they are (no
                // Translate), and runs FindKey twice, after the message.
                if (tok.size() > 2)
                {
                    count = atoi(tok[2].c_str());
                    m_message = tok[1] + std::string(" ") + tok[2]
                        + std::string("\xb0\xb3 \xc8\xb9\xb5\xe6");
                }
                else
                    m_message = tok[1] + std::string(" \xc8\xb9\xb5\xe6    ");
                g_session.AddItem(g_itemTable.FindKey(tok[1].c_str()), count);
                m_980 = g_itemTable.FindKey(tok[1].c_str());
#if defined(ARC_RELEASE_E3)
                // E3 2001 then replaces the Korean message
                // by an English one with the item's English name
                // (the diary entry's second name), and "a" or "an" for one
                // item. The name is destroyed before m_macroState is set,
                // so it has its own block.
                {
                    std::string name = g_itemTable.m_names[m_980].name2;
                    if (count > 1)
                        m_message = "Got " + tok[2] + " &y" + name + "&w";
                    else if (strchr("aeiou", *name.c_str()))
                        m_message = "Got an &y" + name + "&w ";
                    else
                        m_message = "Got a &y" + name + "&w ";
                }
#endif
#else
                m_980 = g_itemTable.FindKey(tok[1].c_str());
                if (tok.size() > 2)
                {
                    count = atoi(tok[2].c_str());
                    m_message = g_itemTable.m_items[m_980]->m_name + std::string(" ")
                        + tok[2] + std::string(Translate("\xc8\xb9\xb5\xe6"));
                }
                else
                    m_message = g_itemTable.m_items[m_980]->m_name + " "
                        + std::string(Translate("\xc8\xb9\xb5\xe6"));
                g_session.AddItem(m_980, count);
#endif
                m_macroState = 2;
            }
            else if (tok[0] == "getgold")
            {
                int gold = atoi(tok[1].c_str());
#ifdef ARC_FAMILY_2001
                // The 2001 family does not translate.
                m_message = tok[1] + std::string("\xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6");
#if defined(ARC_RELEASE_E3)
                // E3 2001 replaces it with an English one.
                m_message = "Got &y" + tok[1] + "&w Gields";
#endif
#else
                m_message = tok[1] + std::string(Translate("\xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6"));
#endif
                g_session.AddGold(gold);
                m_macroState = 2;
            }
            else if (tok[0] == "dir")
            {
                if (who == NULL)
                    ShowError("dir : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 5, atoi(tok[1].c_str()), 0, 0);
            }
            else if (tok[0] == "dirpad")
            {
                // The number pad as a compass, relative to the camera.
                int cyaw = (int)((CArcturusView*)GetView())->GetYaw();
                int pad = atoi(tok[1].c_str());
                // BUG-RSA-013: `dirpad` with 5 or an out-of-range value uses an uninitialised angle.
                int angle = 0;
                bool valid = true;
                switch (pad)
                {
                case 3: angle = cyaw + 45; break;
                case 2: angle = cyaw; break;
                case 1: angle = cyaw - 45; break;
                case 6: angle = cyaw + 90; break;
                case 5:
                    ShowError("\xba\xb4\xbd\xc5\xbe\xc6 dirpad \xb8\xa6 5 \xb9\xf8\xc0\xb8\xb7\xce \xc7\xcf\xb8\xe9 \xbe\xee\xb5\xf0\xb8\xa6 \xba\xb8\xb3\xc4");
                    valid = false;
                    break;
                case 4: angle = cyaw - 90; break;
                case 9: angle = cyaw + 135; break;
                case 8: angle = cyaw + 180; break;
                case 7: angle = cyaw - 135; break;
                default:
                    valid = false;
                    break;
                }
                if (valid)
                {
                    while (angle < 0)
                        angle += 360;
                    while (angle > 360)
                        angle -= 360;
                    if (who)
                        who->Message(0, 5, angle, 0, 0);
                }
            }
            else if (tok[0] == "blur")
            {
                int on = atof(tok[1].c_str()) == 0 ? 0 : 1;
                int col = (atoi(tok[3].c_str()) << 16) + (atoi(tok[4].c_str()) << 8)
                    + atoi(tok[5].c_str());
                if (who == NULL)
                    ShowError("blur : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 0x2B, on, (intptr_t)(atof(tok[2].c_str()) * 5), col);
            }
            else if (tok[0] == "jump")
            {
                if (who)
                    who->Message(0, 0x1B, (intptr_t)(atof(tok[1].c_str()) * 100),
                        (int)(atof(tok[2].c_str()) * 100), (int)(atof(tok[3].c_str()) * 100));
            }
            else if (tok[0] == "see")
            {
                CMacroActor* target = GetWorld()->FindMacroActor(tok[1].c_str());
                if (target == NULL)
                    ShowError(tok[1].c_str());
                if (who == NULL)
                    ShowError("see : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who && target)
                    who->Message(target, 6, 0, 0, 0);
            }
            else if (tok[0] == "shadow")
            {
                if (who == NULL)
                    ShowError("shadow : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                {
                    // BUG-RSA-026: `shadow on`/`shadow off` are read with atoi.
                    int shadowOn = (tok[1] == "on") ? 1 : (tok[1] == "off") ? 0 : atoi(tok[1].c_str());
                    who->Message(0, 0x17, shadowOn, 0, 0);
                }
            }
            else if (tok[0] == "show")
            {
                if (who == NULL)
                    ShowError("show : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 1, 0, 0, 0);
            }
            else if (tok[0] == "hide")
            {
                if (who == NULL)
                    ShowError("hide : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 2, 0, 0, 0);
            }
            else if (tok[0] == "warp")
            {
                if (who == NULL)
                    ShowError("warp : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                {
                    if (tok.size() > 3)
                        who->Message(0, 3, atoi(tok[1].c_str()), atoi(tok[2].c_str()),
                            (int)atof(tok[3].c_str()));
                    else
                        who->Message(0, 3, atoi(tok[1].c_str()), atoi(tok[2].c_str()), -1);
                }
            }
            else if (tok[0] == "move")
            {
                if (who == NULL)
                    ShowError("move : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 4, (intptr_t)atof(tok[1].c_str()), (intptr_t)atof(tok[2].c_str()), 0);
            }
            else if (tok[0] == "move2")
            {
                if (who == NULL)
                    ShowError("move2 : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                CMacroActor* target = GetWorld()->FindMacroActor(tok[1].c_str());
                if (who && target)
                    who->Message(0, 4, (intptr_t)target->m_pos.x, (intptr_t)target->m_pos.z, 0);
            }
            else if (tok[0] == "step")
            {
                if (who == NULL)
                    ShowError("step : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 0x2F, 0, 0, 0);
            }
            else if (tok[0] == "setspeed")
            {
                if (who == NULL)
                    ShowError("setspeed : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 0xF, (intptr_t)(atof(tok[1].c_str()) * 100), 0, 0);
            }
            else if (tok[0] == "action")
            {
                if (who == NULL)
                    ShowError("action : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 0x13, atoi(tok[1].c_str()), 0, 0);
            }
            else if (tok[0] == "motion")
            {
                if (who == NULL)
                    ShowError("motion : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 0x14, atoi(tok[1].c_str()), atoi(tok[2].c_str()), 0);
            }
            else if (tok[0] == "emotion")
            {
                if (who == NULL)
                    ShowError("emotion : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                {
                    if (tok.size() > 2)
                        who->Message(0, 0x15, atoi(tok[1].c_str()), atoi(tok[2].c_str()), 0);
                    else
                        who->Message(0, 0x15, atoi(tok[1].c_str()), 0, 0);
                }
            }
            else if (tok[0] == "actionrepeat")
            {
                if (who == NULL)
                    ShowError("actionrepeat : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    who->Message(0, 0x13, atoi(tok[1].c_str()), 1, 0);
            }
            else if (tok[0] == "setactspeed")
            {
                // BUG-RSA-015: the popup misspells the command name.
                // BUG-RSA-029: `setactspeed 0` is not rejected and makes the animation divide by zero.
                if (who == NULL)
                    ShowError("setactspeed : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                {
                    int spd = tok.GetInt(1);
                    if (spd > 0)
                        who->Message(0, 0x10, spd, 0, 0);
                }
            }
            else if (tok[0] == "msg")
            {
                m_message = tok[1];
                m_macroState = 2;
            }
            else if (tok[0] == "header")
            {
                m_headerTimer = 100;
                m_headerText = tok[1];
                noah::dialogue::rememberPlate(m_headerText, 0, 2);
                if (tok.size() == 3)
                    m_headerFlag = 1;
                else
                    m_headerFlag = 0;
            }
            else if (tok[0] == "focus")
            {
                who = GetWorld()->FindMacroActor(tok[1]);
                if (who == NULL)
                    ShowError("focus : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    ((CArcturusView*)GetView())->m_follow = who;
            }
            else if (tok[0] == "focusleader")
            {
                std::string name = g_session.m_chars[g_session.m_party[0]].m_engName;
                who = GetWorld()->FindMacroActor(name);
                if (who == NULL)
                    ShowError("focus : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                if (who)
                    ((CArcturusView*)GetView())->m_follow = who;
            }
            else if (tok[0] == "nextangle")
            {
                g_nextCameraAngle = (float)atoi(tok[1].c_str());
                m_game.m_warpAngle = g_nextCameraAngle;
            }
            else if (tok[0] == "setcamera")
            {
                ((CArcturusView*)GetView())->SetYawNow((float)atoi(tok[1].c_str()));
                if (tok.size() >= 3)
                    ((CArcturusView*)GetView())->SetDistanceNow((float)atoi(tok[2].c_str()));
                if (tok.size() >= 4)
                    ((CArcturusView*)GetView())->SetPitchNow((float)atoi(tok[3].c_str()));
            }
            else if (tok[0] == "movecamera")
            {
                ((CArcturusView*)GetView())->SetGoalYaw((float)atoi(tok[1].c_str()));
                if (tok.size() >= 3)
                    ((CArcturusView*)GetView())->SetGoalDistance((float)atoi(tok[2].c_str()));
                if (tok.size() >= 4)
                    ((CArcturusView*)GetView())->SetGoalPitch((float)atoi(tok[3].c_str()));
            }
            else if (tok[0] == "setcamerapos")
            {
                if (tok.size() != 4)
                {
                    ShowError("setcamerapos \xb9\xae\xb9\xfd \xc0\xdf\xb8\xf8 - usage : setcamerapos x y z");
                    ShowError("\xc7\xe3\xb3\xaa \xb4\xe7\xbd\xc5\xc0\xcc \xbd\xc3\xb5\xb5\xc7\xdf\xb4\xf8 \xb9\xae\xc0\xe5\xc0\xba...");
                    ShowError(m_scheduleIt->second.m_text.c_str());
                }
                ((CArcturusView*)GetView())->SetTargetNow((float)atof(tok[1].c_str()),
                    (float)atof(tok[2].c_str()), (float)atof(tok[3].c_str()));
                ((CArcturusView*)GetView())->m_follow = 0;
            }
            else if (tok[0] == "movecamerapos")
            {
                ((CArcturusView*)GetView())->SetGoalTarget((float)atof(tok[1].c_str()),
                    (float)atof(tok[2].c_str()), (float)atof(tok[3].c_str()));
                ((CArcturusView*)GetView())->m_follow = 0;
            }
            else if (tok[0] == "setcameraspeed")
            {
                ((CArcturusView*)GetView())->m_speed = (float)atof(tok[1].c_str());
                if (tok.size() >= 3)
                    ((CArcturusView*)GetView())->m_yawStep = (float)atof(tok[2].c_str());
                if (tok.size() >= 4)
                    ((CArcturusView*)GetView())->m_distanceStep = (float)atof(tok[3].c_str());
                if (tok.size() >= 5)
                    ((CArcturusView*)GetView())->m_pitchStep = (float)atof(tok[4].c_str());
            }
            else if (tok[0] == "holdcamerapos")
            {
                ((CArcturusView*)GetView())->HoldTarget();
                ((CArcturusView*)GetView())->m_follow = 0;
            }
            else if (tok[0] == "setfaded")
            {
                m_game.m_fade = 5;
                m_game.m_fadeTime = 0;
                if (tok.size() > 1)
                {
                    int r = atoi(tok[1].c_str());
                    int g = atoi(tok[2].c_str());
                    int b = atoi(tok[3].c_str());
                    m_game.m_fadeColor = (r << 16) + (g << 8) + b;
                }
                else
                    m_game.m_fadeColor = 0;
            }
            else if (tok[0] == "pushcamera")
                ((CArcturusView*)GetView())->PushPose();
            else if (tok[0] == "popcamera")
                ((CArcturusView*)GetView())->PopPose();
            else if (tok[0] == "unlockplay")
                m_playLock = 0;
            else if (tok[0] == "moveto")
            {
                if (tok.size() > 2)
                {
                    g_partyX = atof(tok[2].c_str());
                    g_partyZ = atof(tok[3].c_str());
                    if (tok.size() > 4)
                        g_partyY = atof(tok[4].c_str());
                    else
                        g_partyY = -1.0f;
                }
                if (m_game.m_fade >= 3)
                    g_sceneManager.ChangeScene(tok[1]);
                else
                {
                    m_game.m_fade = 2;
                    m_game.m_fadeTime = 0;
                }
                m_game.m_warp.x = g_partyX;
                m_game.m_warp.y = g_partyY;
                m_game.m_warp.z = g_partyZ;
                m_game.m_warpMap = tok[1].c_str();
            }
            else if (tok[0] == "sysex")
            {
                // The screen effects.
                int fxCounter = m_fxCounter;
                m_fxCounter = 0;
                if (tok[1] == "white")
                    m_fxMode = 1;
                else if (tok[1] == "vilname")
                {
                    if (tok.size() < 4)
                    {
                        ShowError("Usage : sysex vilname left.tga right.tga [type] [\xbd\xc3\xb0\xa3]");
                        ShowError("\xc7\xe3\xb3\xaa \xb4\xe7\xbd\xc5\xc0\xcc \xbd\xc3\xb5\xb5\xc7\xdf\xb4\xf8 \xb9\xae\xc0\xe5\xc0\xba...");
                        ShowError(m_scheduleIt->second.m_text.c_str());
                    }
                    m_fxMode = 2;
                    m_vilName[0] = tok[2];
                    m_vilName[1] = tok[3];
                    if (tok.size() >= 5)
                        m_vilStyle = tok.GetInt(4);
                    else
                        m_vilStyle = 0;
                    if (tok.size() == 6)
                        m_vilTime = tok.GetInt(5);
                    else if (m_vilStyle == 1)
                        m_vilTime = 150;
                    else
                        m_vilTime = 300;
                }
                else if (tok[1] == "magic")
                {
                    if (who)
                        who->Message(0, 0x16, atoi(tok[2].c_str()), 0, 0);
                }
                else if (tok[1] == "header")
                {
                    int slot;
                    int time;
                    if (tok.size() >= 4)
                        slot = atoi(tok[3].c_str());
                    else
                        slot = 0;
                    if (tok.size() >= 5)
                        time = atoi(tok[4].c_str());
                    else
                        time = 50;
                    // BUG-RSA-028: `sysex header` does not check its slot number.
                    if (slot >= 0 && slot < 5)
                    {
                        m_capOn[slot] = 1;
                        m_capTime[slot] = time;
                        m_capText[slot] = tok[2];
                    }
                    m_fxCounter = fxCounter;
                    m_headerFlick = 0;
                }
                else if (tok[1] == "headerflick")
                {
                    // BUG-RSA-027: `sysex headerflick` reads its own name as the count.
                    m_headerFlick = abs(tok.GetInt(2));
                }
                else if (tok[1] == "crowd")
                {
                    m_fxCounter = fxCounter;
                    int pos = atoi(tok[2].c_str());
                    int type = atoi(tok[3].c_str());
                    if (pos == 6)
                    {
                        if (who == NULL)
                            ShowError("sysex crowd : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                        if (who)
                        {
                            if (tok.size() == 6)
                                who->Message(0, 0x2A, (intptr_t)tok[4].c_str(), type, atoi(tok[5].c_str()));
                            else
                                who->Message(0, 0x2A, (intptr_t)tok[4].c_str(), type, 100);
                        }
                    }
                    else if (pos < 0 || pos > 5)
                    {
                        // BUG-RSA-021: `sysex crowd` with a bad position repeats its popup forever.
                        ShowError("crowd : illegal pos range");
                    }
                    else
                    {
                        m_crowdType[pos] = type;
                        m_crowdText[pos] = tok[4];
                        noah::dialogue::rememberPlate(m_crowdText[pos], m_crowdType[pos], 1);
                        if (tok.size() == 6)
                            m_crowdTime[pos] = atoi(tok[5].c_str());
                        else
                            m_crowdTime[pos] = 100;
                    }
                }
                else if (tok[1] == "quake")
                {
                    m_fxMode = 4;
                    if (tok.size() < 3)
                    {
                        m_quakeAxis = 0;
                        m_quakeScale = 1.0f;
                        m_quakeTime = -1;
                    }
                    else if (tok.size() < 4)
                    {
                        m_quakeAxis = atoi(tok[2].c_str());
                        m_quakeScale = 1.0f;
                        m_quakeTime = -1;
                    }
                    else if (tok.size() < 5)
                    {
                        m_quakeAxis = atoi(tok[2].c_str());
                        m_quakeScale = atoi(tok[3].c_str()) / 100.0f;
                        m_quakeTime = -1;
                    }
                    else
                    {
                        m_quakeAxis = atoi(tok[2].c_str());
                        m_quakeScale = atoi(tok[3].c_str()) / 100.0f;
                        m_quakeTime = atoi(tok[4].c_str());
                    }
                }
                else if (tok[1] == "stopquake")
                    m_quakeTime = 0;
                else if (tok[1] == "memo")
                {
                    if (atoi(tok[2].c_str()) == 0)
                    {
                        m_memo = 0;
                        m_fxMode = 0;
                    }
                    else
                    {
                        m_memo = 1;
                        m_fxMode = 3;
                    }
                }
                else if (tok[1] == "effect")
                {
                    if (who == NULL)
                        // BUG-RSA-025: the `sysex effect` NULL popup names the wrong command.
                        ShowError("sysex effect : \xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                    if (who)
                        who->Message(0, 0x33, atoi(tok[2].c_str()), 0, 0);
                }
                else
                    ShowError("Unknown Sysex");
            }
            else if (tok[0] == "setframerate")
                SetFrameRate(atoi(tok[1].c_str()));
            else if (tok[0] == "macro")
            {
                // Chain to the next cutscene; the load is not checked.
                ResetFrameTimer();
                GetWorld()->EndMacro();
                m_macro = dynamic_cast<CMacroRes*>(GetResMgr()->Get(tok[1]));
                m_game.m_nextState = 6;
            }
            else if (tok[0] == "opendoor")
            {
                const char* name = tok[1].c_str();
                CActor* door = GetWorld()->FindModel(tok[1].c_str());
                if (door == NULL)
                {
                    ShowError("\xb8\xb5\xc5\xa9\xbf\xa1\xb7\xaf");
                    ShowError(name);
                }
                else if (tok.size() > 2)
                    door->Message(0, 7, atoi(tok[2].c_str()), 0, 0);
                else
                    door->Message(0, 7, 0, 0, 0);
            }
            else if (tok[0] == "closedoor")
            {
                const char* name = tok[1].c_str();
                CActor* door = GetWorld()->FindModel(tok[1].c_str());
                if (door == NULL)
                {
                    ShowError("\xb8\xb5\xc5\xa9\xbf\xa1\xb7\xaf");
                    ShowError(name);
                }
                else if (tok.size() > 2)
                    door->Message(0, 8, atoi(tok[2].c_str()), 0, 0);
                else
                    door->Message(0, 8, 0, 0, 0);
            }
            else if (tok[0] == "joinparty")
            {
                if (g_session.JoinParty(g_session.FindCharacter(tok[1])))
                {
                    C2dActor* follow = ((CArcturusView*)GetView())->m_follow;
                    GetWorld()->RemoveParty();
                    GetWorld()->SpawnParty();
                    ((CArcturusView*)GetView())->m_10C = ((CArcturusView*)GetView())->m_follow;
                    ((CArcturusView*)GetView())->m_follow = follow;
                }
            }
            else if (tok[0] == "leaveparty")
            {
                C2dActor* follow = ((CArcturusView*)GetView())->m_follow;
                GetWorld()->RemoveParty();
                g_session.LeavePlayer(g_session.FindCharacter(tok[1]));
                GetWorld()->SpawnParty();
                ((CArcturusView*)GetView())->m_10C = ((CArcturusView*)GetView())->m_follow;
                ((CArcturusView*)GetView())->m_follow = follow;
            }
            else if (tok[0] == "setleader")
            {
                C2dActor* follow = ((CArcturusView*)GetView())->m_follow;
                GetWorld()->RemoveParty();
                g_session.SetLeader(g_session.GetPartySlot(g_session.FindCharacter(tok[1])));
                GetWorld()->SpawnParty();
                ((CArcturusView*)GetView())->m_10C = ((CArcturusView*)GetView())->m_follow;
                ((CArcturusView*)GetView())->m_follow = follow;
            }
            else if (tok[0] == "//")
            {
            }
            else if (tok[0] == "callbattle")
            {
                CArcturusActor* enemy = GetWorld()->FindFieldEnemy(tok[1]);
                if (enemy)
                    g_gameFrame->Message(enemy, 0, 0, enemy->m_battleLine, enemy->m_eventLine);
            }
            else if (tok[0] == "moveaccel")
            {
                if (who == NULL)
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                if (tok.size() == 6)
                {
                    float v[5];
                    v[0] = atof(tok[1].c_str());
                    v[1] = atof(tok[2].c_str());
                    v[2] = atof(tok[3].c_str());
                    v[3] = atof(tok[4].c_str());
                    v[4] = atof(tok[5].c_str());
                    if (who)
                        who->Message(0, 0x22, (intptr_t)v, 0, 0);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: moveaccel x y z startspeed accel(\xbc\xfd\xc0\xda\xb4\xc2 \xba\xce\xb5\xbf\xbc\xd2\xbc\xf6\xc7\xfc)");
            }
            else if (tok[0] == "setangle")
            {
                if (who == NULL)
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                if (tok.size() == 4)
                {
                    float x = atof(tok[1].c_str());
                    float y = atof(tok[2].c_str());
                    float z = atof(tok[3].c_str());
                    if (who)
                        who->Message(0, 0x23, (intptr_t)&x, (intptr_t)&y, (intptr_t)&z);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setangle x y z");
            }
            else if (tok[0] == "setresource")
            {
                if (tok.size() > 1)
                    GetResMgr()->Get(tok[1]);
            }
            else if (tok[0] == "settga")
            {
                if (tok.size() > 1)
                    g_tgaTextures.Get(tok[1].c_str());
            }
            else if (tok[0] == "setanglespeed")
            {
                if (who == NULL)
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                if (tok.size() == 4)
                {
                    float x = atof(tok[1].c_str());
                    float y = atof(tok[2].c_str());
                    float z = atof(tok[3].c_str());
                    if (who)
                        who->Message(0, 0x24, (intptr_t)&x, (intptr_t)&y, (intptr_t)&z);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setanglespeed x y z");
            }
            else if (tok[0] == "moveangle")
            {
                if (who == NULL)
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                if (tok.size() == 4)
                {
                    float x = atof(tok[1].c_str());
                    float y = atof(tok[2].c_str());
                    float z = atof(tok[3].c_str());
                    if (who)
                        who->Message(0, 0x25, (intptr_t)&x, (intptr_t)&y, (intptr_t)&z);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: moveangle x y z");
            }
            else if (tok[0] == "rotateforever")
            {
                if (who == NULL)
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                if (who)
                    who->Message(0, 0x27, 0, 0, 0);
            }
            else if (tok[0] == "stoprotate")
            {
                if (who == NULL)
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                if (who)
                    who->Message(0, 0x26, 0, 0, 0);
            }
            else if (tok[0] == "addaction")
            {
                if (tok.size() == 4)
                {
                    if (who)
                        who->Message(0, 0x28, atoi(tok[1].c_str()), atoi(tok[2].c_str()), atoi(tok[3].c_str()));
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: addaction \xbe\xd7\xbc\xc7\xb9\xf8\xc8\xa3 \xbd\xc3\xc0\xdb\xc7\xc1\xb7\xa1\xc0\xd3\xb9\xf8\xc8\xa3 \xb3\xa1\xc7\xc1\xb7\xb9\xc0\xd3\xb9\xf8\xc8\xa3");
            }
            else if (tok[0] == "setaction")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x13, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setaction \xbe\xd7\xbc\xc7\xb9\xf8\xc8\xa3");
            }
            else if (tok[0] == "setrepeattype")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x32, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setrepeattype \xbc\xfd\xc0\xda(0==\xc7\xd1\xb9\xf8\xb8\xb8 1== \xb0\xe8\xbc\xd3\xb9\xdd\xba\xb9)");
            }
            else if (tok[0] == "setactionspeed")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x29, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setactionspeed \xbe\xd7\xbc\xc7\xbc\xd3\xb5\xb5(1 \xc0\xcc\xb0\xa1\xc0\xe5\xba\xfc\xb8\xa7)");
            }
            else if (tok[0] == "setframe")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x30, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setframe \xc7\xc1\xb7\xb9\xc0\xd3\xb9\xf8\xc8\xa3");
            }
            else if (tok[0] == "stopaction")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x31, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: stopaction");
            }
            else if (tok[0] == "gravity")
            {
                if (who)
                    who->Message(0, 0x34, 0, 0, 0);
                else
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
            }
            else if (tok[0] == "nogravity")
            {
                if (who)
                    who->Message(0, 0x35, 0, 0, 0);
                else
                    ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
            }
            else if (tok[0] == "gravityfactor")
            {
                if (tok.size() == 2)
                {
                    float f = atof(tok[1].c_str());
                    if (who)
                        who->Message(0, 0x36, (intptr_t)&f, 0, 0);
                }
                else
                    // BUG-RSA-015: misspelled error string.
                    ShowError("Syntax Error In gravityfactor");
            }
            else if (tok[0] == "frictionfactor")
            {
                if (tok.size() == 2)
                {
                    float f = atof(tok[1].c_str());
                    if (who)
                        who->Message(0, 0x39, (intptr_t)&f, 0, 0);
                }
                else
                    ShowError("Syntax Error In frictionfactor");
            }
            else if (tok[0] == "springfactor")
            {
                if (tok.size() == 2)
                {
                    float f = atof(tok[1].c_str());
                    if (who)
                        who->Message(0, 0x38, (intptr_t)&f, 0, 0);
                }
                else
                    ShowError("Syntax Error In springfactor");
            }
            else if (tok[0] == "rsxeffect")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x3a, atoi(tok[1].c_str()), 0, 0);
                }
                else
                    ShowError("Syntax Error In rsxeffect");
            }
            else if (tok[0] == "alphawhenopaque")
            {
                if (tok.size() == 2)
                {
                    if (who)
                        who->Message(0, 0x3b, atoi(tok[1].c_str()), 0, 0);
                }
                else
                    ShowError("Syntax Error In alphawhenopaque");
            }
            else if (tok[0] == "setmovespeed")
            {
                if (tok.size() == 4)
                {
                    if (who)
                    {
                        // Five floats as in moveaccel; the frame layout shows the original reserved 20 bytes.
                        float v[5];
                        v[0] = atof(tok[1].c_str());
                        v[1] = atof(tok[2].c_str());
                        v[2] = atof(tok[3].c_str());
                        if (who)
                            who->Message(0, 0x37, (intptr_t)v, 0, 0);
                    }
                    else
                        ShowError("\xc7\xf6\xc0\xe7 \xc3\xa4\xb3\xce\xc0\xc7 \xbe\xd7\xc5\xcd\xb0\xa1 NULL\xc0\xd3");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setspeed x y z");
            }
            else if (tok[0] == "activate")
            {
                if (tok.size() == 2)
                {
                    CActor* maker = GetWorld()->FindMapActor(tok[1].c_str());
                    if (maker)
                        maker->Message(0, 9, 0, 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xc4\xc6\xbc\xc5\xac\xb8\xde\xc0\xcc\xc4\xbf \xc0\xcc\xb8\xa7");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: activate \xc6\xc4\xc6\xbc\xc5\xac\xb8\xde\xc0\xcc\xc4\xbf\xc0\xcc\xb8\xa7");
            }
            else
                RunSystemCommand(tok, -1);
            m_scheduleIt++;
        }
        else
            m_macroTick++;
        break;

    case 1:
        // Wait for the message window, unless skipping ahead.
        if (m_messageState == 0 || m_messageState == 7)
            m_macroState = 0;
        if (m_macroTick < m_startTick)
            m_macroState = 0;
        break;

    case 2:
        // Wait for a key or a click, unless skipping ahead.
        if (g_keyPad->GetButton(4) == KEY_PRESSED
            || g_keyPad->GetButton(5) == KEY_PRESSED
            || g_mouse.GetLeftButton() == 1
            || g_mouse.GetRightButton() == 1)
        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("desanmwydenaohnncwri.wav");
#endif
            if (g_keyPad->GetButton(4) == KEY_PRESSED)
                g_keyPad->Consume(4);
            if (g_keyPad->GetButton(5) == KEY_PRESSED)
                g_keyPad->Consume(5);
            m_macroState = 0;
            m_message.erase();
        }
        if (g_keyPad->GetButton(4) && g_keyPad->GetButton(5))
        {
            if (g_keyPad->GetButton(4) == KEY_PRESSED)
                g_keyPad->Consume(4);
            if (g_keyPad->GetButton(5) == KEY_PRESSED)
                g_keyPad->Consume(5);
            m_macroState = 0;
            m_message.erase();
        }
        if (m_macroTick < m_startTick)
        {
            m_macroState = 0;
            m_message.erase();
        }
        break;
    }

    // A key or click turns the page of a waiting message window.
    if (m_messageState == 5)
    {
        if (g_keyPad->GetButton(4) == KEY_PRESSED
            || g_keyPad->GetButton(5) == KEY_PRESSED
            || g_mouse.GetLeftButton() == 1
            || g_mouse.GetRightButton() == 1)
        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // China and the 2001 family play the Korean file name.
            PlayWave("\xb4\xeb\xbb\xe7\xb3\xd1\xb1\xe6\xb6\xa7\xb3\xaa\xbf\xc0\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
            PlayWave("desanmwydenaohnncwri.wav");
#endif
            if (g_keyPad->GetButton(4) == KEY_PRESSED)
                g_keyPad->Consume(4);
            if (g_keyPad->GetButton(5) == KEY_PRESSED)
                g_keyPad->Consume(5);
            m_messageState = 2;
            m_messageLine--;
            while (!m_messageFlow.empty() && m_messageFlow.back() == '\0')
                m_messageFlow.pop_back();
            m_messageTimer = 0;
        }
        if (m_macroTick < m_startTick)
        {
            m_macroState = 0;
            m_messageState = 0;
        }
    }

    GetWorld()->UpdateMacro();
    GetWorld()->TickModels();
    GetWorld()->UpdateAfterimages();
    TickCaption();
    UpdateMessage();
    UpdateEffects();
    UpdateWeather();
    ((CArcturusView*)GetView())->UpdateCutscene();
    ++s_frames;
    }

    if (noah::settings::redrawingBackground || WaitFrame())
    {
        if (m_dispBmpOn)
            g_dispBmp.Draw();
        else
        {
            if (m_pictures[0])
            {
                m_rc->Clear(1);
                if (m_rc->BeginScene())
                {
                    for (int i = 0; i < 4; i++)
                        m_rc->DrawPicture(m_pictures[i], i);
                    m_rc->EndScene();
                }
            }
            else if (m_pictures[4])
            {
                m_rc->Clear(1);
                if (m_rc->BeginScene())
                {
                    m_rc->DrawPicture(m_pictures[4], 4);
                    m_rc->EndScene();
                }
            }
            else
                m_rc->Clear(1);

            if (m_rc->BeginScene())
            {
                if (m_moviePlaying)
                {
                    if (!noah::settings::redrawingBackground && m_avi.IsFinished())
                    {
                        m_moviePlaying = 0;
                        m_avi.Stop();
                    }
                    else
                    {
                        if (!noah::settings::redrawingBackground)
                            m_avi.DecodeFrame();
                        RECT rc;
                        rc.top = 0;
                        rc.bottom = m_rc->m_height;
                        rc.left = 0;
                        rc.right = m_rc->m_width;
                        m_rc->DrawMovie(&rc, m_avi.m_left.GetTexture(),
                                        m_avi.m_right.GetTexture(), 1.0f, 0xFFFFFF);
                    }
                }
                else
                {
                    if (((CArcturusView*)GetView())->m_keyLock == 0
                        || ((CArcturusView*)GetView())->m_noMap == 0)
                    {
                        if (((CArcturusView*)GetView())->m_skyName != s_noSky)
                        {
                            m_rc->DrawSky(((CArcturusView*)GetView())->GetYaw(),
                                ((CArcturusView*)GetView())->GetPitch(),
                                g_textures.GetOrLoad(
                                    ((CArcturusView*)GetView())->m_skyName.c_str(), 0));
                        }
                    }
                    if (m_game.m_fade != 5)
                        ((CArcturusView*)GetView())->DrawCutscene(m_rc);
                    DrawWeather(m_rc);
                    UpdateFade();
                }
                m_rc->EndScene();
            }
        }

        if (m_rc->BeginScene())
        {
            DrawCompass();
            DrawCaptions();
            m_rc->EndScene();
        }

        if (IsScreenBusy() && m_rc->Lock())
        {
            DrawBattleCaption();
            DrawCrowdText();
            m_rc->Unlock();
        }

        if ((m_messageState == 5 || m_macroState == 2) && !noah::dialogue::hideMessageBox() && m_rc->BeginScene())
        {
            DrawMoreMark(m_rc, m_rc->m_width - 40, m_rc->m_height - 30);
            m_rc->EndScene();
        }

        if (m_rc->BeginScene())
        {
            DrawTimeAttack();
            m_rc->EndScene();
        }

        if (!noah::settings::redrawingBackground)
        {
            CheckScreenshot();
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Macro);
            m_rc->Present();
        }
    }
}
