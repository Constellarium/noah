// battle_result.cpp - the battle results screen
// (CArcturusFrame state 3) and its small helpers.
//
// When state 3 starts, the state change calls SnapshotResults: it
// darkens the last battle frame and keeps it in save slot 0, which the
// results screen draws under its panels. The helpers below it draw the
// digit bitmaps, scale the experience by the level difference and name
// the skill or spell a member learns at a level.

#include "Common.h"
#include "platform/settings.h"
#include <stdio.h>
#include <string.h>
#include "App.h"
#include "RC.h"
#include "UiHud.h"
#include "ArcturusFrame.h"
#include "ArcturusActor.h"
#include "ArcturusView.h"
#include "Controller.h"
#include "Input.h"
#include "Item.h"
#include "Music.h"
#include "Session.h"
#include "Wave.h"
#include "Texture.h"
#include "TgaTexture.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Magic.h"
#include "Skill.h"
#include "UI.h"
#include "BattleTotals.h"

// Darken the whole screen to about 47 % (a black rectangle
// with alpha 0x77) over the last battle frame and save the back buffer
// into slot 0.
void CArcturusFrame::SnapshotResults()
{
    RECT rect;
    rect.top = 0;
    rect.bottom = m_rc->m_height;
    rect.left = 0;
    rect.right = m_rc->m_width;
    // The last battle frame is kept before the swap. On Android the back
    // buffer is undefined after the swap, so darkening it here is wrong.
    m_rc->DrawStoredBattleFrame();
    if (m_rc->BeginScene())
    {
        m_rc->FillRect(&rect, 0x77000000, 0x77000000);
        m_rc->EndScene();
    }
    if (m_rc->Lock())
    {
        m_rc->SaveRect(0, 0, 0, m_rc->m_width, m_rc->m_height);
        m_rc->Unlock();
    }
}

// Draw the decimal string `text` (at most 6 digits) with the
// bitmaps userinterface\result\0.bmp ... 9.bmp, 17 pixels a digit,
// right-aligned so the last digit ends at x + 102.
void __fastcall DrawResultNumber(CRC* rc, int x, int y, const char* text)
{
    if (strlen(text) > 6 || strlen(text) < 0)
    {
        ShowError("\xc7\xe3\xbf\xeb \xba\xd2\xb0\xa1\xb4\xc9 \xbc\xf6\xc4\xa1 \xc0\xd4\xb4\xcf\xb4\xd9. Code:601");
        return;
    }
    x += 102 - strlen(text) * 17;
    for (unsigned int i = 0; i < strlen(text); i++)
    {
        if (text[i] == '1')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\1.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '2')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\2.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '3')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\3.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '4')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\4.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '5')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\5.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '6')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\6.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '7')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\7.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '8')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\8.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '9')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\9.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else if (text[i] == '0')
        {
            DrawBitmap(rc, x, y, "userinterface\\result\\0.bmp", 1, 0xFFFFFF);
            x += 17;
        }
        else
            ShowError("\xbe\xcb\xbc\xf6 \xbe\xf8\xb4\xc2 \xbc\xf6\xc4\xa1 \xc0\xd4\xb4\xcf\xb4\xd9.");
    }
}

// The experience one member gets, by the level difference
// to the last enemy killed. A reduced share is
// always at least 1.
int __fastcall ExpByLevelGap(int memberLevel, int enemyLevel, int exp)
{
    int gap = enemyLevel - memberLevel;
    int newExp;
    if (gap <= -11)
        newExp = exp * 0.05 + 1;
    else if (gap <= -10)
        newExp = exp * 0.1 + 1;
    else if (gap <= -9)
        newExp = exp * 0.2 + 1;
    else if (gap <= -8)
        newExp = exp * 0.3 + 1;
    else if (gap <= -7)
        newExp = exp * 0.4 + 1;
    else if (gap <= -6)
        newExp = exp * 0.5 + 1;
    else if (gap == -5)
        newExp = exp * 0.6 + 1;
    else if (gap == -4)
        newExp = exp * 0.7 + 1;
    else if (gap == -3)
        newExp = exp * 0.8 + 1;
    else if (gap == -2)
        newExp = exp * 0.9 + 1;
    else if (gap == -1)
        newExp = exp;
    else if (gap == 0)
        newExp = exp;
    else if (gap == 1)
        newExp = exp;
    else if (gap == 2)
        newExp = exp * 1.25;
    else if (gap == 3)
        newExp = exp * 1.55;
    else if (gap == 4)
        newExp = exp * 1.75;
    else
        newExp = exp * 2;
    return newExp;
}

// The skill or spell a character learns at a
// level, one table per character (SkillAtLevel below picks one).
// Character 1 and 10. Bug: switches on the
// character id instead of the level, so it never matches.
int __fastcall SkillsAt1(int charId, int level)
{
    // BUG-BATTLE-005: the results screen compares charId instead of level.
    switch (level)
    {
    case 8:
        return 0x61;
    case 18:
        return 0x62;
    case 55:
        return 0x63;
    }
    return 0;
}

int __fastcall SkillsAt2(int charId, int level)
{
    // BUG-BATTLE-005: the results screen compares charId instead of level.
    switch (level)
    {
    case 3:
        return 0x65;
    case 25:
        return 0x66;
    }
    return 0;
}

int __fastcall SkillsAt4(int charId, int level)
{
    // BUG-BATTLE-005: the results screen compares charId instead of level.
    switch (level)
    {
    case 5:
        return 0x67;
    case 34:
        return 0x68;
    case 63:
        return 0x69;
    }
    return 0;
}

// Character 6. The second level 1 test (0x6F) is never reached.
int __fastcall SkillsAt6(int charId, int level)
{
    if (level == 1)
        return 0x7C;
    if (level == 1)
        return 0x6F;
    if (level == 8)
        return 0x70;
    if (level == 9)
        return 0x71;
    if (level == 10)
        return 0x74;
    if (level == 15)
        return 0x78;
    if (level == 17)
        return 0x72;
    if (level == 20)
        return 0x75;
    if (level == 21)
        return 0x79;
    if (level == 30)
        return 0x76;
    if (level == 35)
        return 0x73;
    if (level == 34)
        return 0x7A;
    if (level == 45)
        return 0x7B;
    if (level == 50)
        return 0x77;
    return 0;
}

// Character 7. The second level 1 test (0x7D) is never reached.
int __fastcall SkillsAt7(int charId, int level)
{
    if (level == 1)
        return 0x7C;
    if (level == 1)
        return 0x7D;
    if (level == 23)
        return 0x7E;
    return 0;
}

// Character 5.
int __fastcall SkillsAt5(int charId, int level)
{
    if (level == 15)
        return 0x6A;
    if (level == 18)
        return 0x6B;
    if (level == 21)
        return 0x6C;
    return 0;
}

// Character 8.
int __fastcall SkillsAt8(int charId, int level)
{
    if (level == 1)
        return 0x6D;
    if (level == 50)
        return 0x6E;
    return 0;
}

// Character 0 and 9.
int __fastcall SkillsAt0(int charId, int level)
{
    if (level == 3)
        return 0x11;
    if (level == 6)
        return 0x12;
    if (level == 7)
        return 0x31;
    if (level == 9)
        return 0x23;
    if (level == 10)
        return 0x13;
    if (level == 12)
        return 0x32;
    if (level == 13)
        return 0x17;
    if (level == 15)
        return 0x14;
    if (level == 17)
        return 0x33;
    if (level == 19)
        return 0x34;
    if (level == 20)
        return 0x15;
    if (level == 22)
        return 0x19;
    if (level == 23)
        return 0x35;
    if (level == 24)
        return 0x18;
    if (level == 26)
        return 0x36;
    if (level == 27)
        return 0x16;
    if (level == 29)
        return 0x37;
    if (level == 42)
        return 0x1D;
    if (level == 50)
        return 0x38;
    return 0;
}

// Character 3.
int __fastcall SkillsAt3(int charId, int level)
{
    if (level == 32)
        return 4;
    if (level == 35)
        return 3;
    if (level == 42)
        return 0x1D;
    if (level == 44)
        return 1;
    if (level == 48)
        return 2;
    if (level == 56)
        return 7;
    return 0;
}

// The skill or spell id announced when character `charId`
// reaches `level`, or 0.
int __fastcall SkillAtLevel(int charId, int level)
{
    switch (charId)
    {
    case 0:
    case 9:
        return SkillsAt0(charId, level);
    case 1:
    case 10:
        return SkillsAt1(charId, level);
    case 2:
    case 11:
        return SkillsAt2(charId, level);
    case 3:
        return SkillsAt3(charId, level);
    case 4:
        return SkillsAt4(charId, level);
    case 5:
        return SkillsAt5(charId, level);
    case 6:
        return SkillsAt6(charId, level);
    case 7:
        return SkillsAt7(charId, level);
    case 8:
        return SkillsAt8(charId, level);
    }
    return 0;
}

// The battle totals record, filled during the battle and
// by the battle event commands: g_battleTotals
// (BattleTotals.h, defined in combat_phase.cpp).

// The state of the results screen. All are put back to these values
// when the screen closes.
static int   s_firstFrame[4] = { 1, 1, 1, 1 };  // 00676008 per member: not paid yet
static int   s_spinning = 1;        // 00676018 the roulette turns
static int   s_panelX[4] = { 0x28, 0x159, 0x28, 0x159 };    // 0067601C
static int   s_panelY[4] = { 0xA5, 0xA5, 0x14A, 0x14A };    // 0067602C
static int   s_fade = 0x28;         // 0067603C the level-up fade, in frames
static int   s_spinDelay = 1;       // 00676040 frames per roulette step
static int   s_skillIndex = -1;     // 00676044 the member whose new skill shows
// Explicit zero-initialisation puts these in declaration order in .bss.
// Left uninitialised, they would be ordered by name and the block would
// not match the original.
static char  s_base5Text[4][0x80] = { 0 };  // 00E2C0FC the base stats as text
static char  s_base4Text[4][0x80] = { 0 };  // 00E2C2FC
static char  s_base3Text[4][0x80] = { 0 };  // 00E2C4FC
static char  s_base2Text[4][0x80] = { 0 };  // 00E2C6FC
static int   s_countStep = 0;       // 00E2C8FC the experience counter's step
static int   s_oldLevel[4] = { 0 }; // 00E2C900
static char  s_base1Text[4][0x80] = { 0 };  // 00E2C910
static char  s_needText[4][0x80] = { 0 };   // 00E2CB10 the experience for the next level
static char  s_expText[4][0x80] = { 0 };    // 00E2CD10 the counted experience
static int   s_levelUp[4] = { 0 };  // 00E2CF10
static int   s_levelPanel = 0;      // 00E2CF20 the level-up panel is shown
static int   s_itemShown[10] = { 0 }; // 00E2CF24
static int   s_itemPhase = 0;       // 00E2CF4C
static int   s_itemsDone = 0;       // 00E2CF50
static int   s_sliding = 0;         // 00E2CF54
static int   s_panelOpen = 0;       // 00E2CF58
static int   s_stopping = 0;        // 00E2CF5C the roulette slows down
static int   s_mvp[4] = { 0 };      // 00E2CF60
static int   s_skillPhase = 0;      // 00E2CF70
static int   s_skillShown = 0;      // 00E2CF74
static int   s_goldPhase = 0;       // 00E2CF78
static int   s_tailping = 0;        // 00E2CF7C a member carries the Tailping
static int   s_tailpingShown = 0;   // 00E2CF80
static int   s_expGain[4] = { 0 };  // 00E2CF84
static int   s_expBefore[4] = { 0 }; // 00E2CF94
static int   s_expShown[4] = { 0 }; // 00E2CFA4
static int   s_newSkill[4] = { 0 }; // 00E2CFB4
static int   s_expNeeded[4] = { 0 }; // 00E2CFC4
static int   s_cfd4[4] = { 0 };     // 00E2CFD4 cleared only
static int   s_phase = 0;           // 00E2CFE4 0 experience ... 6 close
static int   s_cfe8 = 0;            // 00E2CFE8 cleared only
static int   s_phaseTime = 0;       // 00E2CFEC
static int   s_item = 0;            // 00E2CFF0 the item shown
static int   s_slide = 0;           // 00E2CFF4 the panel slide, 0 .. 16
static int   s_spin = 0;            // 00E2CFF8 the roulette position, 0 .. 15
static int   s_pose[4] = { 0 };     // 00E2CFFC
static float s_alpha = 0;           // 00E2D00C

// The frame function of state 3, the battle results screen.
// The roulette picks how the experience is
// shared, then the members' counters run up, then the level-ups, the
// new skills, the items, the money and the Tailping notice follow, one
// phase at a time.
void CArcturusFrame::UpdateResults()
{
    int ox = (m_rc->m_width - 640) / 2;
    int top = (m_rc->m_height - 480) / 2;
    int cx = g_mouse.GetX();
    int cy = g_mouse.GetY();

    if (!noah::settings::redrawingBackground)
    {

    if (g_battleTotals.m_result == 1 || g_battleTotals.m_exp <= 0)
    {
        memset(s_expText, 0, 0x200);
        memset(s_expBefore, 0, 0x10);
        memset(s_expShown, 0, 0x10);
        memset(s_expNeeded, 0, 0x10);
        memset(s_levelUp, 0, 0x10);
        memset(s_firstFrame, 1, 0x10);
        memset(s_itemShown, 0, 0x28);
        memset(s_needText, 0, 0x200);
        memset(s_base1Text, 0, 0x200);
        memset(s_oldLevel, 0, 0x10);
        memset(s_expGain, 0, 0x10);
        memset(s_mvp, 0, 0x10);
        memset(s_newSkill, 0, 0x10);
        memset(s_cfd4, 0, 0x10);
        s_phase = 0;
        s_countStep = 0;
        s_cfe8 = 0;
        s_phaseTime = 0;
        s_item = 0;
        s_fade = 0x28;
        s_slide = 0;
        s_spin = 0;
        s_spinDelay = 1;
        s_skillIndex = -1;
        s_alpha = 0;
        s_itemPhase = 0;
        s_itemsDone = 0;
        s_sliding = 0;
        s_panelOpen = 0;
        s_spinning = 1;
        s_stopping = 0;
        s_skillPhase = 0;
        s_skillShown = 0;
        s_goldPhase = 0;
        s_tailping = 0;
        s_tailpingShown = 0;
        if (m_prevState == 6)
        {
            m_game.m_returnToEvent = 1;
            ((CArcturusView*)GetView())->RestorePose();
        }
        else if (m_prevState == 4 || m_prevState == 7 || m_prevState == 1)
        {
            m_game.m_nextState = 0;
        }
        else
        {
            m_game.m_nextState = m_prevState;
        }
        m_rc->FreeBuckets();
        if (g_gameFrame->m_fieldMusicTrack != -1 && g_gameFrame->m_fieldMusicGroup != -1)
            PlayMusic(g_gameFrame->m_fieldMusicGroup, g_gameFrame->m_fieldMusicTrack);
        else
            StopMusic();
        return;
    }

    s_phaseTime++;
    if (s_phaseTime >= 150 && s_levelPanel)
    {
        if (s_skillPhase)
        {
            s_phase = 2;
            s_phaseTime = 0;
            if (s_skillIndex > g_battleTotals.m_partySize - 1)
            {
                s_skillShown = 0;
                s_skillPhase = 0;
            }
            else
            {
                s_skillShown = 1;
                s_skillIndex++;
                if (s_skillIndex > g_battleTotals.m_partySize - 1)
                {
                    s_skillPhase = 0;
                    s_phaseTime = 0;
                }
            }
        }
        else if (g_battleTotals.m_itemCount > 0)
        {
            s_phaseTime = 0;
            s_sliding = 0;
            s_itemPhase = 1;
            s_levelPanel = 0;
            s_phase = 3;
            s_item = g_battleTotals.m_items[0];
        }
        else if (g_battleTotals.m_gold > 0)
        {
            s_phaseTime = 0;
            s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb1\xdd\xb0\xed.wav");
#else
            PlayWave("gmgo.wav");
#endif
            s_sliding = 0;
            s_itemPhase = 0;
            s_levelPanel = 0;
            s_phase = 4;
        }
        else
        {
            s_phaseTime = 0;
            s_sliding = 0;
            s_itemPhase = 0;
            s_levelPanel = 0;
            s_goldPhase = 0;
            if (s_tailping)
            {
                s_tailpingShown = 1;
                s_phase = 5;
            }
            else
            {
                s_phase = 6;
            }
        }
    }

    if (s_phaseTime >= 150 && s_skillPhase)
    {
        if (s_skillIndex > g_battleTotals.m_partySize - 1)
        {
            s_skillPhase = 0;
            s_phaseTime = 0;
            s_skillShown = 0;
            if (g_battleTotals.m_itemCount > 0)
            {
                s_phaseTime = 0;
                s_sliding = 0;
                s_itemPhase = 1;
                s_levelPanel = 0;
                s_phase = 3;
                s_item = g_battleTotals.m_items[0];
            }
            else if (g_battleTotals.m_gold > 0)
            {
                s_phaseTime = 0;
                s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                PlayWave("gmgo.wav");
#endif
                s_sliding = 0;
                s_itemPhase = 0;
                s_levelPanel = 0;
                s_phase = 4;
            }
            else
            {
                s_phaseTime = 0;
                s_sliding = 0;
                s_itemPhase = 0;
                s_levelPanel = 0;
                s_goldPhase = 0;
                if (s_tailping)
                {
                    s_tailpingShown = 1;
                    s_phase = 5;
                }
                else
                {
                    s_phase = 6;
                }
            }
        }
        else
        {
            s_skillIndex++;
            if (s_skillIndex > g_battleTotals.m_partySize - 1)
            {
                s_skillPhase = 0;
                s_phaseTime = 0;
            }
        }
    }

    if (s_phaseTime >= 150 && s_itemPhase)
    {
        if (s_itemsDone)
        {
            if (g_battleTotals.m_gold > 0)
            {
                s_phaseTime = 0;
                s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                PlayWave("gmgo.wav");
#endif
                s_sliding = 0;
                s_itemPhase = 0;
                s_levelPanel = 0;
                s_phase = 4;
            }
            else
            {
                s_itemPhase = 0;
                s_goldPhase = 0;
                if (s_tailping)
                {
                    s_tailpingShown = 1;
                    s_phase = 5;
                }
                else
                {
                    s_phase = 6;
                }
            }
        }
        else
        {
            for (int i = 0; i < g_battleTotals.m_itemCount; i++)
            {
                if (s_itemShown[i] == 0)
                {
                    s_phaseTime = 0;
                    s_itemShown[i] = 1;
                    s_itemPhase = 1;
                    s_item = g_battleTotals.m_items[i];
                    if (i == g_battleTotals.m_itemCount - 1 || g_battleTotals.m_items[i] < 6)
                        s_itemsDone = 1;
                    break;
                }
            }
        }
    }

    if (s_phaseTime >= 150 && s_goldPhase)
    {
        s_goldPhase = 0;
        if (s_tailping)
        {
            s_tailpingShown = 1;
            s_phase = 5;
        }
        else
        {
            s_phase = 6;
        }
    }

    if (m_game.m_stateTime % 1 == 0 && s_levelPanel)
    {
        if (s_fade <= 0)
        {
            s_fade = 0;
            s_sliding = 1;
        }
        else
        {
            s_fade--;
        }
        if (s_alpha >= 1.0f)
            s_alpha = 1.0f;
        else
            s_alpha += 0.025f;
    }

    if (s_sliding)
    {
        if (s_slide > 15)
        {
            s_sliding = 0;
            s_panelOpen = 1;
        }
        else
        {
            s_slide++;
        }
    }

    if (m_game.m_stateTime % 1 == 0 && s_spinning)
    {
        if (s_stopping)
        {
            s_spinDelay = 1;
            s_spinning = 0;
        }
        else if (s_spin >= 15)
        {
            s_spin = 0;
        }
        else
        {
            s_spin++;
        }
    }

    if (m_game.m_stateTime % s_spinDelay == 0 && s_stopping)
    {
        s_spinDelay++;
        if (s_spinDelay > 8)
        {
            switch (s_spin)
            {
            case 0:
                s_stopping = 0;
                break;
            case 4:
                s_stopping = 0;
                break;
            case 8:
                s_stopping = 0;
                break;
            case 12:
                s_stopping = 0;
                break;
            case 15:
                s_spin = 0;
                break;
            default:
                s_spin++;
                break;
            }
        }
        else if (s_spin >= 15)
        {
            s_spin = 0;
        }
        else
        {
            s_spin++;
        }
    }

    s_countStep = g_battleTotals.m_exp / 200 / g_battleTotals.m_partySize + 1;

    if (s_spinning == 0 && s_stopping == 0)
    {
        if (s_firstFrame[0])
        {
            for (int i = 0; i < g_battleTotals.m_itemCount; i++)
                g_session.AddItem(g_battleTotals.m_items[i], 1);
            for (int slot = 0; slot < g_battleTotals.m_partySize; slot++)
            {
                int id = g_battleTotals.m_party[slot];
                // The Tailping ("\xc5\xd7\xc0\xcf\xc7\xce") breaks after its third battle.
                if (g_itemTable.GetItem(g_session.m_chars[id].GetWeapon())->m_key == "\xc5\xd7\xc0\xcf\xc7\xce")
                {
                    s_tailping = 1;
                    g_session.m_vars["\xc5\xd7\xc0\xcf\xc7\xce\xbb\xe7\xbf\xeb\xc8\xbd\xbc\xf6"]++;
                    if (g_session.m_vars["\xc5\xd7\xc0\xcf\xc7\xce\xbb\xe7\xbf\xeb\xc8\xbd\xbc\xf6"] >= 3)
                        g_session.m_chars[id].SetWeapon(g_itemTable.FindKey("(\xb9\xab\xb1\xe2\xbe\xf8\xc0\xbd)"));
                    break;
                }
            }
        }
        for (int i = 0; i < g_battleTotals.m_partySize; i++)
        {
            if (s_firstFrame[i])
            {
                s_firstFrame[i] = 0;
                if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "sizz"
                    || g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "maria"
                    || g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "elluard")
                    s_pose[i] = Rand(2);
                s_expBefore[i] = g_session.m_chars[g_battleTotals.m_party[i]].GetExp();
                s_expShown[i] += s_expBefore[i];
                s_oldLevel[i] = g_session.m_chars[g_battleTotals.m_party[i]].m_level;
                sprintf(s_base1Text[i], "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase1());
                sprintf(s_base2Text[i], "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase2());
                sprintf(s_base3Text[i], "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase3());
                sprintf(s_base4Text[i], "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase4());
                sprintf(s_base5Text[i], "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase5());
                if (s_spin == 12)
                {
                    // The leader takes it all.
                    if (g_session.m_party[0] == g_battleTotals.m_party[i])
                    {
                        s_expGain[i] = ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp);
                        // The Stone Earring ("\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5") doubles the share.
                        if (g_itemTable.GetItem(g_session.m_chars[g_battleTotals.m_party[i]].GetNeck())->m_key == "\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5")
                            s_expGain[i] += ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp);
                        g_session.m_chars[g_battleTotals.m_party[i]].SetExp(g_session.m_chars[g_battleTotals.m_party[i]].GetExp() + s_expGain[i]);
                        if (s_oldLevel[i] == g_session.m_chars[g_battleTotals.m_party[i]].m_level)
                        {
                            s_levelUp[i] = 0;
                        }
                        else
                        {
                            s_levelUp[i] = 1;
                            s_levelPanel = 1;
                        }
                    }
                    else
                    {
                        s_expGain[i] = 0;
                    }
                }
                else if (s_spin == 4)
                {
                    // The MVP takes half, the others share the rest.
                    if (g_battleTotals.m_mvp == g_battleTotals.m_party[i])
                    {
                        s_mvp[i] = 1;
                        if (g_battleTotals.m_partySize == 1)
                        {
                            s_expGain[i] = ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp);
                            if (g_itemTable.GetItem(g_session.m_chars[g_battleTotals.m_party[i]].GetNeck())->m_key == "\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5")
                                s_expGain[i] += ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp);
                        }
                        else
                        {
                            s_expGain[i] = ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp / 2);
                            if (g_itemTable.GetItem(g_session.m_chars[g_battleTotals.m_party[i]].GetNeck())->m_key == "\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5")
                                // BUG-BATTLE-034: the Stone Earring adds the whole battle EXP.
                                s_expGain[i] += ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp / 2);
                        }
                        g_session.m_chars[g_battleTotals.m_party[i]].SetExp(g_session.m_chars[g_battleTotals.m_party[i]].GetExp() + s_expGain[i]);
                        if (s_oldLevel[i] == g_session.m_chars[g_battleTotals.m_party[i]].m_level)
                        {
                            s_levelUp[i] = 0;
                        }
                        else
                        {
                            s_levelUp[i] = 1;
                            s_levelPanel = 1;
                        }
                    }
                    else
                    {
                        s_mvp[i] = 0;
                        // BUG-BATTLE-030: an MVP stop with a one-member party divides by zero.
                        int shareExp = g_battleTotals.m_partySize > 1 ? (g_battleTotals.m_exp / 2 / (g_battleTotals.m_partySize - 1)) : g_battleTotals.m_exp;
                        s_expGain[i] = ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, shareExp);
                        if (g_itemTable.GetItem(g_session.m_chars[g_battleTotals.m_party[i]].GetNeck())->m_key == "\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5")
                            s_expGain[i] += ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, shareExp);
                        g_session.m_chars[g_battleTotals.m_party[i]].SetExp(g_session.m_chars[g_battleTotals.m_party[i]].GetExp() + s_expGain[i]);
                        if (s_oldLevel[i] == g_session.m_chars[g_battleTotals.m_party[i]].m_level)
                        {
                            s_levelUp[i] = 0;
                        }
                        else
                        {
                            s_levelUp[i] = 1;
                            s_levelPanel = 1;
                        }
                    }
                }
                else
                {
                    // Equal shares.
                    s_expGain[i] = ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp) / g_battleTotals.m_partySize;
                    if (g_itemTable.GetItem(g_session.m_chars[g_battleTotals.m_party[i]].GetNeck())->m_key == "\xbd\xba\xc5\xe6\xc0\xcc\xbe\xee\xb8\xb5")
                        // BUG-BATTLE-034: the Stone Earring adds the whole battle EXP.
                        s_expGain[i] += ExpByLevelGap(g_session.m_chars[g_battleTotals.m_party[i]].m_level, g_battleTotals.m_enemyLevel, g_battleTotals.m_exp) / g_battleTotals.m_partySize;
                    g_session.m_chars[g_battleTotals.m_party[i]].SetExp(g_session.m_chars[g_battleTotals.m_party[i]].GetExp() + s_expGain[i]);
                    if (s_oldLevel[i] == g_session.m_chars[g_battleTotals.m_party[i]].m_level)
                    {
                        s_levelUp[i] = 0;
                    }
                    else
                    {
                        s_levelUp[i] = 1;
                        s_levelPanel = 1;
                    }
                }
                if (s_levelUp[i])
                {
                    int skill = SkillAtLevel(g_battleTotals.m_party[i], g_session.m_chars[g_battleTotals.m_party[i]].m_level);
                    if (skill > 0)
                    {
                        s_skillPhase = 1;
                        s_newSkill[i] = skill;
                    }
                    g_session.m_chars[g_battleTotals.m_party[i]].m_hp = g_session.m_chars[g_battleTotals.m_party[i]].m_maxHp;
                    g_session.m_chars[g_battleTotals.m_party[i]].m_mp = g_session.m_chars[g_battleTotals.m_party[i]].m_maxMp;
                    g_session.m_chars[g_battleTotals.m_party[i]].m_sp1 = g_session.m_chars[g_battleTotals.m_party[i]].m_maxSp1;
                    g_session.m_chars[g_battleTotals.m_party[i]].m_sp2 = g_session.m_chars[g_battleTotals.m_party[i]].m_maxSp2;
                    g_session.m_chars[g_battleTotals.m_party[i]].m_sp3 = g_session.m_chars[g_battleTotals.m_party[i]].m_maxSp3;
                }
            }
            s_expShown[i] += s_countStep;
            s_expNeeded[i] = 0;
            for (int j = 0; j < g_session.m_chars[g_battleTotals.m_party[i]].m_level; j++)
                s_expNeeded[i] += g_session.m_expTable[j];
            if (s_expShown[i] >= s_expBefore[i] + s_expGain[i] || s_phase >= 1)
            {
                s_expShown[i] = s_expBefore[i] + s_expGain[i];
                if (s_phase == 0)
                {
                    for (int j = 0; j < g_battleTotals.m_partySize; j++)
                    {
                        s_phaseTime = 0;
                        if (s_levelUp[j])
                        {
                            s_fade = 0x28;
                            s_levelPanel = 1;
                            s_itemPhase = 0;
                            s_phase = 1;
                            break;
                        }
                        else if (g_battleTotals.m_itemCount > 0)
                        {
                            s_phaseTime = 0;
                            s_sliding = 0;
                            s_itemPhase = 1;
                            s_levelPanel = 0;
                            s_phase = 3;
                            s_item = g_battleTotals.m_items[0];
                        }
                        else if (g_battleTotals.m_gold > 0)
                        {
                            s_phaseTime = 0;
                            s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                            PlayWave("gmgo.wav");
#endif
                            s_sliding = 0;
                            s_itemPhase = 0;
                            s_levelPanel = 0;
                            s_phase = 4;
                        }
                        else
                        {
                            s_phaseTime = 0;
                            s_sliding = 0;
                            s_itemPhase = 0;
                            s_levelPanel = 0;
                            s_goldPhase = 0;
                            if (s_tailping)
                            {
                                s_tailpingShown = 1;
                                s_phase = 5;
                            }
                            else
                            {
                                s_phase = 6;
                            }
                        }
                    }
                }
            }
            else
            {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                PlayWave("\xbc\xfd\xc0\xda\xbf\xc0\xb8\xa7.wav");
#else
                PlayWave("stza_up_.wav");
#endif
            }
            if (g_session.m_chars[g_battleTotals.m_party[i]].m_level >= 99)
            {
                sprintf(s_expText[i], "999999");
                sprintf(s_needText[i], "0");
            }
            else
            {
                sprintf(s_expText[i], "%d", s_expShown[i]);
                sprintf(s_needText[i], "%d", s_expNeeded[i]);
            }
        }
    }

    // A click or the action buttons: while the roulette turns they stop
    // it, afterwards they skip to the next phase.
    if (g_mouse.GetLeftButton() == KEY_PRESSED
        || g_mouse.GetLeftButton() == KEY_DOUBLE
        || g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED
        || g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED)
    {
        if (s_spinning)
        {
            s_stopping = 1;
        }
        else
        {
            switch (s_phase)
            {
            case 0:
            {
                    for (int i = 0; i < g_battleTotals.m_partySize; i++)
                    {
                        if (s_levelUp[i])
                        {
                            s_phaseTime = 0;
                            s_levelPanel = 1;
                            s_itemPhase = 0;
                            s_phase = 1;
                            break;
                        }
                    else if (g_battleTotals.m_itemCount > 0)
                    {
                        s_phaseTime = 0;
                        s_sliding = 0;
                        s_itemPhase = 1;
                        s_levelPanel = 0;
                        s_phase = 3;
                        s_item = g_battleTotals.m_items[0];
                    }
                    else if (g_battleTotals.m_gold > 0)
                    {
                        s_phaseTime = 0;
                        s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                        PlayWave("gmgo.wav");
#endif
                        s_sliding = 0;
                        s_itemPhase = 0;
                        s_levelPanel = 0;
                        s_phase = 4;
                    }
                    else
                    {
                        s_phaseTime = 0;
                        s_sliding = 0;
                        s_itemPhase = 0;
                        s_levelPanel = 0;
                        s_goldPhase = 0;
                        if (s_tailping)
                        {
                            s_tailpingShown = 1;
                            s_phase = 5;
                        }
                        else
                        {
                            s_phase = 6;
                        }
                    }
                    }
                break;
            }
            case 1:
                if (s_skillPhase)
                {
                    s_phase = 2;
                }
            else if (g_battleTotals.m_itemCount > 0)
            {
                s_phaseTime = 0;
                s_sliding = 0;
                s_itemPhase = 1;
                s_levelPanel = 0;
                s_panelOpen = 1;
                s_phase = 3;
                s_item = g_battleTotals.m_items[0];
            }
            else if (g_battleTotals.m_gold > 0)
            {
                s_phaseTime = 0;
                s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                PlayWave("gmgo.wav");
#endif
                s_sliding = 0;
                s_itemPhase = 0;
                s_levelPanel = 0;
                s_panelOpen = 1;
                s_phase = 4;
            }
            else
            {
                s_phaseTime = 0;
                s_sliding = 0;
                s_itemPhase = 0;
                s_levelPanel = 0;
                s_panelOpen = 1;
                s_goldPhase = 0;
                if (s_tailping)
                {
                    s_tailpingShown = 1;
                    s_phase = 5;
                }
                else
                {
                    s_phase = 6;
                }
            }
                break;
            case 2:
                if (s_skillIndex > g_battleTotals.m_partySize - 1)
                {
                    s_skillShown = 0;
                    s_skillPhase = 0;
                    s_phaseTime = 0;
                    if (g_battleTotals.m_itemCount > 0)
                    {
                        s_phaseTime = 0;
                        s_sliding = 0;
                        s_itemPhase = 1;
                        s_levelPanel = 0;
                        s_panelOpen = 1;
                        s_phase = 3;
                        s_item = g_battleTotals.m_items[0];
                    }
                else if (g_battleTotals.m_gold > 0)
                {
                    s_phaseTime = 0;
                    s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                    PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                    PlayWave("gmgo.wav");
#endif
                    s_sliding = 0;
                    s_itemPhase = 0;
                    s_levelPanel = 0;
                    s_panelOpen = 1;
                    s_phase = 4;
                }
                else
                {
                    s_phaseTime = 0;
                    s_sliding = 0;
                    s_itemPhase = 0;
                    s_levelPanel = 0;
                    s_panelOpen = 1;
                    s_goldPhase = 0;
                    if (s_tailping)
                    {
                        s_tailpingShown = 1;
                        s_phase = 5;
                    }
                    else
                    {
                        s_phase = 6;
                    }
                }
                }
                else
                {
                    s_skillShown = 1;
                    s_skillIndex++;
                    if (s_skillIndex > g_battleTotals.m_partySize - 1)
                    {
                        s_skillPhase = 0;
                        s_phaseTime = 0;
                    }
                }
                break;
            case 3:
                if (s_itemsDone)
                {
                    if (g_battleTotals.m_gold > 0)
                    {
                        s_phaseTime = 0;
                        s_itemPhase = 0;
                        s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                        PlayWave("gmgo.wav");
#endif
                        s_phase = 4;
                    }
                    else
                    {
                        s_itemPhase = 0;
                        s_goldPhase = 0;
                        if (s_tailping)
                        {
                            s_tailpingShown = 1;
                            s_phase = 5;
                        }
                        else
                        {
                            s_phase = 6;
                        }
                    }
                }
                else
                {
                    for (int i = 0; i < g_battleTotals.m_itemCount; i++)
                    {
                        if (!s_itemShown[i])
                        {
                            s_phaseTime = 0;
                            s_itemShown[i] = 1;
                            s_itemPhase = 1;
                            s_item = g_battleTotals.m_items[i];
                            if (i == g_battleTotals.m_itemCount - 1 || g_battleTotals.m_items[i] < 6)
                                s_itemsDone = 1;
                            break;
                        }
                    }
                }
                break;
            case 4:
                s_goldPhase = 0;
                if (s_tailping)
                {
                    s_tailpingShown = 1;
                    s_phase = 5;
                }
                else
                {
                    s_phase = 6;
                }
                break;
            case 5:
                s_tailpingShown = 0;
                s_phase = 6;
                break;
            case 6:
                memset(s_expText, 0, 0x200);
                memset(s_expBefore, 0, 0x10);
                memset(s_expShown, 0, 0x10);
                memset(s_expNeeded, 0, 0x10);
                memset(s_levelUp, 0, 0x10);
                memset(s_firstFrame, 1, 0x10);
                memset(s_itemShown, 0, 0x28);
                memset(s_needText, 0, 0x200);
                memset(s_base1Text, 0, 0x200);
                memset(s_oldLevel, 0, 0x10);
                memset(s_expGain, 0, 0x10);
                memset(s_mvp, 0, 0x10);
                memset(s_newSkill, 0, 0x10);
                memset(s_cfd4, 0, 0x10);
                s_phase = 0;
                s_countStep = 0;
                s_cfe8 = 0;
                s_phaseTime = 0;
                s_item = 0;
                s_fade = 0x28;
                s_slide = 0;
                s_spin = 0;
                s_spinDelay = 1;
                s_alpha = 0;
                s_skillIndex = -1;
                s_itemPhase = 0;
                s_itemsDone = 0;
                s_sliding = 0;
                s_panelOpen = 0;
                s_spinning = 1;
                s_stopping = 0;
                s_skillPhase = 0;
                s_skillShown = 0;
                s_goldPhase = 0;
                s_tailping = 0;
                s_tailpingShown = 0;
                if (m_prevState == 6)
                {
                    m_game.m_returnToEvent = 1;
                    ((CArcturusView*)GetView())->RestorePose();
                }
                else if (m_prevState == 4 || m_prevState == 7 || m_prevState == 1)
                {
                    m_game.m_nextState = 0;
                }
                else
                {
                    m_game.m_nextState = m_prevState;
                }
                m_rc->FreeBuckets();
                if (g_gameFrame->m_fieldMusicTrack != -1 && g_gameFrame->m_fieldMusicGroup != -1)
                    PlayMusic(g_gameFrame->m_fieldMusicGroup, g_gameFrame->m_fieldMusicTrack);
                else
                    StopMusic();
                return;
            }
        }
    }

    }

    RECT scr;
    RECT rect;
    scr.top = 0;
    scr.bottom = m_rc->m_height;
    scr.left = 0;
    scr.right = m_rc->m_width;
    CActRes* anim = (CActRes*)GetResMgr()->Get("system\\cursors.act");
    CSprRes* ptr = (CSprRes*)GetResMgr()->Get("system\\cursors.spr");
    if (noah::settings::redrawingBackground)
    {
        UpdateBattle();
        SnapshotResults();
    }
    if (noah::settings::redrawingBackground || WaitFrame())
    {

        m_rc->Clear(1);
        if (s_sliding)
        {
            if (m_rc->BeginScene())
            {
                m_rc->FillRect(&scr, 0xFFFFFFFF, 0xFFFFFFFF);
                m_rc->EndScene();
            }
        }
        else if (m_rc->Lock())
        {
            // The darkened last battle frame (SnapshotResults).
            m_rc->RestoreRect(0, 0, 0, m_rc->m_width, m_rc->m_height);
            m_rc->Unlock();
        }

        if (m_rc->BeginScene())
        {
            rect.top = top + 0x69;
            rect.left = ox + 0xB9;
            rect.right = ox + 0x134;
            rect.bottom = top + 0xA4;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("result\\\xba\xd0\xb9\xe8\xb9\xe6\xbd\xc4.tga"), 1.0f, 0xFFFFFF, 1, 1);
#else
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("result\\bushrmks.tga"), 1.0f, 0xFFFFFF, 1, 1);
#endif
            m_rc->DrawAct(ox + 0x190, top + 0x99,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                          (CActRes*)GetResMgr()->Get("system\\\xb7\xea\xb7\xbf" "2.act"),
                          (CSprRes*)GetResMgr()->Get("system\\\xb7\xea\xb7\xbf" "2.spr"),
#else
                          (CActRes*)GetResMgr()->Get("system\\rule2.act"),
                          (CSprRes*)GetResMgr()->Get("system\\rule2.spr"),
#endif
                          0, s_spin, 1.0f, 0, 0xFFFFFFFF, 1);
            rect.top = top - 0xA;
            rect.left = ox + 0x40;
            rect.right = ox + 0x140;
            rect.bottom = top + 0x76;
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("result\\battle.tga"), 1.0f, 0xFFFFFF, 1, 1);
            rect.left = ox + 0x140;
            rect.right = ox + 0x240;
            m_rc->DrawTexture(&rect, g_tgaTextures.Get("result\\result.tga"), 1.0f, 0xFFFFFF, 1, 1);
            DrawDialogFrame(m_rc, ox + 0x28, top + 0xA5, 0xC, 7, 1, 0xEEFFFFFF, 0);
            DrawDialogFrame(m_rc, ox + 0x159, top + 0xA5, 0xC, 7, 1, 0xEEFFFFFF, 0);
            DrawDialogFrame(m_rc, ox + 0x28, top + 0x14A, 0xC, 7, 1, 0xEEFFFFFF, 0);
            DrawDialogFrame(m_rc, ox + 0x159, top + 0x14A, 0xC, 7, 1, 0xEEFFFFFF, 0);
            m_rc->EndScene();
        }

        if (m_rc->Lock())
        {
            // The four member panels: the level-up panel, or the EXP got,
            // the total and the rest to the next level.
            for (int i = 0; i < g_battleTotals.m_partySize; i++)
            {
                DrawBitmap(m_rc, ox + s_panelX[i] - 0x14, top + s_panelY[i] + 0x50,
                           "userinterface\\result\\shadow.bmp", 1, 0xFFFFFF);
                if (s_levelUp[i] && s_panelOpen)
                {
                    char level[0x80];
                    sprintf(level, "%d", g_session.m_chars[g_battleTotals.m_party[i]].m_level);
                    DrawBitmap(m_rc, ox + s_panelX[i] + 0x41, top + s_panelY[i] - 0xA,
                               "userinterface\\result\\levelup-s.bmp", 1, 0xFFFFFF);
                    DrawBitmap(m_rc, ox + s_panelX[i] + 0x2D, top + s_panelY[i] + 0x14,
                               "userinterface\\result\\level.bmp", 1, 0xFFFFFF);
                    DrawResultNumber(m_rc, ox + s_panelX[i], top + s_panelY[i] + 0x32, level);
                }
                else
                {
                    char gain[0x80];
                    sprintf(gain, "%d", s_expGain[i]);
                    DrawBitmap(m_rc, ox + s_panelX[i] + 0x2D, top + s_panelY[i] + 0x1E,
                               "userinterface\\result\\get.bmp", 1, 0xFFFFFF);
                    DrawBitmap(m_rc, ox + s_panelX[i] + 0x2D, top + s_panelY[i] + 0x3E,
                               "userinterface\\result\\total.bmp", 1, 0xFFFFFF);
                    DrawBitmap(m_rc, ox + s_panelX[i] + 0x2D, top + s_panelY[i] + 0x5E,
                               "userinterface\\result\\rest.bmp", 1, 0xFFFFFF);
                    DrawResultNumber(m_rc, ox + s_panelX[i] + 0xAA, top + s_panelY[i] + 0x1E, gain);
                    DrawResultNumber(m_rc, ox + s_panelX[i] + 0xAA, top + s_panelY[i] + 0x3E, s_expText[i]);
                    DrawResultNumber(m_rc, ox + s_panelX[i] + 0xAA, top + s_panelY[i] + 0x5E, s_needText[i]);
                }
            }
            m_rc->Unlock();
        }

        if (m_rc->BeginScene())
        {
            for (int i = 0; i < g_battleTotals.m_partySize; i++)
            {
                // The member's sprite: the victory pose for a level-up or
                // the MVP, else action 1 of the standing sprite.
                if ((s_levelUp[i] && s_panelOpen) || s_mvp[i])
                {
                    if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "sizz")
                    {
                        if (s_pose[i])
                        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_1.act");
#else
                            CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz1_1.act");
#endif
                            if (m_game.m_stateTime % 4 == 0)
                                s_cfd4[i]++;
                            if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                                s_cfd4[i] = act->GetFrameCount(0) - 1;
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_1.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_1.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz1_1.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz1_1.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                        else
                        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_2.act");
#else
                            CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz1_2.act");
#endif
                            if (m_game.m_stateTime % 4 == 0)
                                s_cfd4[i]++;
                            if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                                s_cfd4[i] = act->GetFrameCount(0) - 1;
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_2.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_2.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz1_2.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz1_2.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "sizz2")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "2_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz2_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "2_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "2_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz2_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\sizz2_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "maria")
                    {
                        if (s_pose[i])
                        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_1.act");
#else
                            CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah1_1.act");
#endif
                            if (m_game.m_stateTime % 4 == 0)
                                s_cfd4[i]++;
                            if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                                s_cfd4[i] = act->GetFrameCount(0) - 1;
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_1.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_1.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah1_1.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah1_1.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                        else
                        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_2.act");
#else
                            CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah1_2.act");
#endif
                            if (m_game.m_stateTime % 4 == 0)
                                s_cfd4[i]++;
                            if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                                s_cfd4[i] = act->GetFrameCount(0) - 1;
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_2.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_2.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah1_2.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah1_2.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "maria2")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "2_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah2_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "2_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "2_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah2_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\mariah2_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "celine")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbc\xbf\xb8\xb0_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\cell_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbc\xbf\xb8\xb0_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbc\xbf\xb8\xb0_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\cell_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\cell_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "ai")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbe\xc6\xc0\xcc_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\aaii_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbe\xc6\xc0\xcc_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbe\xc6\xc0\xcc_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\aaii_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\aaii_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "elluard")
                    {
                        if (s_pose[i])
                        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_1.act");
#else
                            CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard1_1.act");
#endif
                            if (m_game.m_stateTime % 4 == 0)
                                s_cfd4[i]++;
                            if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                                s_cfd4[i] = act->GetFrameCount(0) - 1;
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_1.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_1.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard1_1.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard1_1.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                        else
                        {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                            CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_2.act");
#else
                            CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard1_2.act");
#endif
                            if (m_game.m_stateTime % 4 == 0)
                                s_cfd4[i]++;
                            if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                                s_cfd4[i] = act->GetFrameCount(0) - 1;
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_2.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_2.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard1_2.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard1_2.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "elluard2")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard2_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard2_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\_elluard2_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "tenzi")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc3\xa2.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz_sp.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        // Tenzi's pose follows the weapon kind (7, 8, 9).
                        if (g_itemTable.m_items[g_session.m_chars[g_battleTotals.m_party[i]].GetWeapon()]->Get(7) == 7)
                        {
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc3\xa2.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc3\xa2.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz_sp.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz_sp.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                        else if (g_itemTable.m_items[g_session.m_chars[g_battleTotals.m_party[i]].GetWeapon()]->Get(7) == 8)
                        {
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xba\xc0.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xba\xc0.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz__b.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz__b.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                        else if (g_itemTable.m_items[g_session.m_chars[g_battleTotals.m_party[i]].GetWeapon()]->Get(7) == 9)
                        {
                            m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                          (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc7\xef\xb9\xf6\xb5\xe5.act"),
                                          (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc7\xef\xb9\xf6\xb5\xe5.spr"),
#else
                                          (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz__hbede.act"),
                                          (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\tenz__hbede.spr"),
#endif
                                          0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                        }
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "peach")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc7\xc7\xc4\xa1_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\pich_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc7\xc7\xc4\xa1_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc7\xc7\xc4\xa1_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\pich_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\pich_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "carrot")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc4\xb3\xb7\xb5_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\crot_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc4\xb3\xb7\xb5_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc4\xb3\xb7\xb5_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\crot_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\crot_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                    else if (g_session.m_chars[g_battleTotals.m_party[i]].m_engName == "kreutzer")
                    {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                        CActRes* act = (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3_1.act");
#else
                        CActRes* act = (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\kuroizeruu_1.act");
#endif
                        if (m_game.m_stateTime % 4 == 0)
                            s_cfd4[i]++;
                        if (s_cfd4[i] >= act->GetFrameCount(0) - 1)
                            s_cfd4[i] = act->GetFrameCount(0) - 1;
                        m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                                      (CActRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3_1.act"),
                                      (CSprRes*)GetResMgr()->Get("\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3_1.spr"),
#else
                                      (CActRes*)GetResMgr()->Get("juyeon\\snripozz\\kuroizeruu_1.act"),
                                      (CSprRes*)GetResMgr()->Get("juyeon\\snripozz\\kuroizeruu_1.spr"),
#endif
                                      0, s_cfd4[i], 1.0f, 0, 0xFFFFFFFF, 1);
                    }
                }
                else
                {
                    m_rc->DrawAct(ox + s_panelX[i] + 0xF, top + s_panelY[i] + 0x5F,
                                  (CActRes*)GetResMgr()->Get(g_session.m_chars[g_battleTotals.m_party[i]].m_actName.c_str()),
                                  (CSprRes*)GetResMgr()->Get(g_session.m_chars[g_battleTotals.m_party[i]].m_sprName.c_str()),
                                  1, 0, 1.0f, 0, 0xFFFFFFFF, 1);
                }
                if (s_mvp[i])
                {
                    rect.top = top + s_panelY[i] - 0x14;
                    rect.left = ox + s_panelX[i] - 5;
                    rect.right = ox + s_panelX[i] + 0x7B;
                    rect.bottom = top + s_panelY[i] + 0x2C;
                    m_rc->DrawTexture(&rect, g_tgaTextures.Get("result\\mvp.tga"), 1.0f, 0xFFFFFF, 1, 1);
                }
                if (s_levelUp[i] && s_panelOpen)
                {
                    // The level-up panel: the five base stats, the old
                    // value on the left and the new one on the right, with
                    // "%" (the up arrow in the system font) when it grew.
                    const char* sym[2] = { "%", "-" };
                    char str[0x80];
                    char vit[0x80];
                    char intl[0x80];
                    char agil[0x80];
                    char lck[0x80];
                    sprintf(str, "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase1());
                    sprintf(vit, "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase2());
                    sprintf(intl, "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase3());
                    sprintf(agil, "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase4());
                    sprintf(lck, "%d", g_session.m_chars[g_battleTotals.m_party[i]].GetBase5());
                    DrawFontText(m_rc, ox + s_panelX[i] + 0x82, top + s_panelY[i] + 0x32, "STR", 0);
                    DrawFontText(m_rc, ox + s_panelX[i] + 0x82, top + s_panelY[i] + 0x44, "VIT", 0);
                    DrawFontText(m_rc, ox + s_panelX[i] + 0x82, top + s_panelY[i] + 0x56, "INT", 0);
                    DrawFontText(m_rc, ox + s_panelX[i] + 0x82, top + s_panelY[i] + 0x68, "AGI", 0);
                    DrawFontText(m_rc, ox + s_panelX[i] + 0x82, top + s_panelY[i] + 0x7A, "LUK", 0);
                    DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xBE, top + s_panelY[i] + 0x32, s_base1Text[i], 0);
                    DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xBE, top + s_panelY[i] + 0x44, s_base2Text[i], 0);
                    DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xBE, top + s_panelY[i] + 0x56, s_base3Text[i], 0);
                    DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xBE, top + s_panelY[i] + 0x68, s_base4Text[i], 0);
                    DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xBE, top + s_panelY[i] + 0x7A, s_base5Text[i], 0);
                    if (strncmp(s_base1Text[i], str, 3))
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x32, sym[0], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x32, str, 1);
                    }
                    else
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x32, sym[1], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x32, str, 0);
                    }
                    if (strncmp(s_base2Text[i], vit, 3))
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x44, sym[0], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x44, vit, 1);
                    }
                    else
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x44, sym[1], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x44, vit, 0);
                    }
                    if (strncmp(s_base3Text[i], intl, 3))
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x56, sym[0], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x56, intl, 1);
                    }
                    else
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x56, sym[1], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x56, intl, 0);
                    }
                    if (strncmp(s_base4Text[i], agil, 3))
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x68, sym[0], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x68, agil, 1);
                    }
                    else
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x68, sym[1], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x68, agil, 0);
                    }
                    if (strncmp(s_base5Text[i], lck, 3))
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x7A, sym[0], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x7A, lck, 1);
                    }
                    else
                    {
                        DrawSystemText(m_rc, ox + s_panelX[i] + 0xC3, top + s_panelY[i] + 0x7A, sym[1], 0);
                        DrawFontTextRight(m_rc, ox + s_panelX[i] + 0xE6, top + s_panelY[i] + 0x7A, lck, 0);
                    }
                }
                if (s_levelUp[i] && s_levelPanel)
                {
                    // "LEVEL UP" zooms in while s_fade counts down.
                    rect.top = top + s_panelY[i] - s_fade * 10;
                    rect.left = ox + s_panelX[i] - s_fade * 10;
                    rect.right = ox + s_panelX[i] + s_fade * 10 + 0x100;
                    rect.bottom = top + s_panelY[i] + s_fade * 10 + 0x100;
                    m_rc->DrawTexture(&rect, g_tgaTextures.Get("result\\levelup-l.tga"), s_alpha, 0xFFFFFF, 1, 1);
                }
            }
            m_rc->EndScene();
        }
        if (s_skillPhase && s_skillShown)
        {
            // BUG-BATTLE-035: the skill-learned notice draws an unset text buffer.
            char msg[0x80];
            msg[0] = 0;
            if (s_skillIndex != -1)
            {
                if (s_newSkill[s_skillIndex] > 0)
                {
#if defined(ARC_RELEASE_CHINA)
                    // China: one pair
                    // of 0x80-byte buffers shared by both branches, not four
                    // 1000-byte ones. The original has a third 0x80-byte block
                    // that no instruction touches; spare stands for that block.
                    // The two copies into the buffers are sprintf with the
                    // text as the format, not strcpy.
                    char nameBuf[0x80];
                    char skillBuf[0x80];
                    char spare[0x80];
                    if (g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_usesMagic)
                    {
                        sprintf(nameBuf, Translate(g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str()));
                        sprintf(skillBuf, Translate(g_magicTable.GetMagicTypeInfo(s_newSkill[s_skillIndex])->name.c_str()));
                        sprintf(msg, Translate("%s %s \xbd\xc0\xb5\xe6"), nameBuf, skillBuf);
                    }
                    else
                    {
                        sprintf(nameBuf, Translate(g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str()));
                        sprintf(skillBuf, Translate(g_skillTable.GetSkillTypeInfo(s_newSkill[s_skillIndex])->name.c_str()));
                        sprintf(msg, Translate("%s %s \xbd\xc0\xb5\xe6"), nameBuf, skillBuf);
                    }
#else
                    if (g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_usesMagic)
                    {
#if defined(ARC_RELEASE_ROTP)
                        // RotP has no
                        // 1000-byte temps; sprintf gets the two Translate
                        // results directly (the spell or skill is evaluated first).
                        sprintf(msg, Translate("%s %s \xbd\xc0\xb5\xe6"),
                            Translate(g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str()),
                            Translate(g_magicTable.GetMagicTypeInfo(s_newSkill[s_skillIndex])->name.c_str()));
#elif defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate
                        // and has no 1000-byte temps; sprintf gets the two c_str() results
                        // directly (RotP's form without Translate; the table name is
                        // pushed first).
                        sprintf(msg, "%s %s \xbd\xc0\xb5\xe6",
                            g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str(),
                            g_magicTable.GetMagicTypeInfo(s_newSkill[s_skillIndex])->name.c_str());    // "%s %s 습득"
#else
                        char name[1000];
                        char magic[1000];
                        strcpy(name, Translate(g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str()));
                        strcpy(magic, Translate(g_magicTable.GetMagicTypeInfo(s_newSkill[s_skillIndex])->name.c_str()));
                        sprintf(msg, Translate("%s %s \xbd\xc0\xb5\xe6"), name, magic);    // "%s %s 습득"
#endif
                    }
                    else
                    {
#if defined(ARC_RELEASE_ROTP)
                        // The same form, for the skill table.
                        sprintf(msg, Translate("%s %s \xbd\xc0\xb5\xe6"),
                            Translate(g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str()),
                            Translate(g_skillTable.GetSkillTypeInfo(s_newSkill[s_skillIndex])->name.c_str()));
#elif defined(ARC_FAMILY_2001)
                        // The 2001 family does not translate
                        // and has no 1000-byte temps; sprintf gets the two c_str() results
                        // directly (RotP's form without Translate; the table name is
                        // pushed first).
                        sprintf(msg, "%s %s \xbd\xc0\xb5\xe6",
                            g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str(),
                            g_skillTable.GetSkillTypeInfo(s_newSkill[s_skillIndex])->name.c_str());    // "%s %s 습득"
#else
                        char name[1000];
                        char sk[1000];
                        strcpy(name, Translate(g_session.m_chars[g_battleTotals.m_party[s_skillIndex]].m_name.c_str()));
                        strcpy(sk, Translate(g_skillTable.GetSkillTypeInfo(s_newSkill[s_skillIndex])->name.c_str()));
                        sprintf(msg, Translate("%s %s \xbd\xc0\xb5\xe6"), name, sk);    // "%s %s 습득"
#endif
                    }
#endif
                }
                else
                {
                    s_skillIndex++;
                    if (s_skillIndex > g_battleTotals.m_partySize - 1)
                    {
                        s_skillPhase = 0;
                        s_phaseTime = 0;
                    }
                }
            }
            if (msg[0] != 0)
            {
                if (m_rc->BeginScene())
                {
                    DrawFrameRow(m_rc, m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xC8, GetStringWidth(msg) / 40, 0, -1);
                    m_rc->EndScene();
                }
                if (m_rc->Lock())
                {
                    m_rc->DrawStringInv(m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xB4, msg, 0, 0xFF, 0xFF, 0xFF);
                    m_rc->Unlock();
                }
            }
        }
        if (s_itemPhase)
        {
            if (s_item < 6)
            {
                // The end of the item list.
                if (g_battleTotals.m_gold > 0)
                {
                    s_phaseTime = 0;
                    s_goldPhase = 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                    PlayWave("\xb1\xdd\xb0\xed.wav");
#else
                    PlayWave("gmgo.wav");
#endif
                    s_sliding = 0;
                    s_itemPhase = 0;
                    s_levelPanel = 0;
                    s_phase = 4;
                }
                else
                {
                    s_itemPhase = 0;
                    s_goldPhase = 0;
                    if (s_tailping)
                    {
                        s_tailpingShown = 1;
                        s_phase = 5;
                    }
                    else
                    {
                        s_phase = 6;
                    }
                }
            }
            else
            {
                // "<item> obtained" with the item's icon.
                char msg[0x80];
#if defined(ARC_FAMILY_2001)
                // The 2001 family uses the item key
                // (+0x04; its ITM has no m_name) and the format as it
                // is (no Translate).
                sprintf(msg, "%s \xc8\xb9\xb5\xe6", g_itemTable.m_items[s_item]->m_key.c_str());
#else
                sprintf(msg, Translate("%s \xc8\xb9\xb5\xe6"), g_itemTable.m_items[s_item]->m_name.c_str());    // "%s 획득"
#endif
                if (m_rc->BeginScene())
                {
                    DrawFrameRow(m_rc, m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xC8, GetStringWidth(msg) / 40, 0, -1);
                    m_rc->EndScene();
                }
                if (m_rc->Lock())
                {
                    DrawBitmap(m_rc, m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x19, top + 0xAF, g_itemTable.m_items[s_item]->m_sprite.c_str(), 1, 0xFFFFFF);
                    m_rc->DrawStringInv(m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20, top + 0xB4, msg, 0, 0xFF, 0xFF, 0xFF);
                    m_rc->Unlock();
                }
            }
        }
        if (s_goldPhase)
        {
            // "<n> gild obtained".
            char msg[0x80];
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate and uses one format string, "%d \xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6".
            sprintf(msg, "%d \xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6", g_battleTotals.m_gold);    // "길드 획득"
#else
            sprintf(msg, "%d %s", g_battleTotals.m_gold, Translate("\xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6"));    // "길드 획득"
#endif
            if (m_rc->BeginScene())
            {
                DrawFrameRow(m_rc, m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xC8, GetStringWidth(msg) / 40, 0, -1);
                m_rc->EndScene();
            }
            if (m_rc->Lock())
            {
                m_rc->DrawStringInv(m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xB4, msg, 0, 0xFF, 0xFF, 0xFF);
                m_rc->Unlock();
            }
        }
        if (m_rc->BeginScene())
        {
            DrawTimeAttack();
            m_rc->DrawAct(cx, cy, anim, ptr, 2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->EndScene();
        }
        if (s_tailpingShown)
        {
            // The Tailping notice: first use, second use, or gone.
            char msg[0x80];
            if (g_session.m_vars["\xc5\xd7\xc0\xcf\xc7\xce\xbb\xe7\xbf\xeb\xc8\xbd\xbc\xf6"] == 1)    // "테일핑사용횟수"
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(msg, "\xc5\xd7\xc0\xcf\xc7\xce\xc0\xbb \xc3\xb9\xb9\xf8\xc2\xb0 \xbb\xe7\xbf\xeb\xc7\xdf\xbd\xc0\xb4\xcf\xb4\xd9.");    // "테일핑을 첫번째 사용했습니다."
#else
                sprintf(msg, Translate("\xc5\xd7\xc0\xcf\xc7\xce\xc0\xbb \xc3\xb9\xb9\xf8\xc2\xb0 \xbb\xe7\xbf\xeb\xc7\xdf\xbd\xc0\xb4\xcf\xb4\xd9."));    // "테일핑을 첫번째 사용했습니다."
#endif
            else if (g_session.m_vars["\xc5\xd7\xc0\xcf\xc7\xce\xbb\xe7\xbf\xeb\xc8\xbd\xbc\xf6"] == 2)
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(msg, "\xc5\xd7\xc0\xcf\xc7\xce\xc0\xbb \xb5\xce\xb9\xf8\xc2\xb0 \xbb\xe7\xbf\xeb\xc7\xdf\xbd\xc0\xb4\xcf\xb4\xd9.");    // "테일핑을 두번째 사용했습니다."
#else
                sprintf(msg, Translate("\xc5\xd7\xc0\xcf\xc7\xce\xc0\xbb \xb5\xce\xb9\xf8\xc2\xb0 \xbb\xe7\xbf\xeb\xc7\xdf\xbd\xc0\xb4\xcf\xb4\xd9."));    // "테일핑을 두번째 사용했습니다."
#endif
            else
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate.
                sprintf(msg, "\xc5\xd7\xc0\xcf\xc7\xce\xc0\xcc \xbb\xe7\xb6\xf3\xc1\xb3\xbd\xc0\xb4\xcf\xb4\xd9.");    // "테일핑이 사라졌습니다."
#else
                sprintf(msg, Translate("\xc5\xd7\xc0\xcf\xc7\xce\xc0\xcc \xbb\xe7\xb6\xf3\xc1\xb3\xbd\xc0\xb4\xcf\xb4\xd9."));    // "테일핑이 사라졌습니다."
#endif
            if (m_rc->BeginScene())
            {
                DrawFrameRow(m_rc, m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xC8, GetStringWidth(msg) / 40, 0, -1);
                m_rc->EndScene();
            }
            if (m_rc->Lock())
            {
                m_rc->DrawStringInv(m_rc->m_width / 2 - GetStringWidth(msg) / 40 * 20 - 0x14, top + 0xB4, msg, 0, 0xFF, 0xFF, 0xFF);
                m_rc->Unlock();
            }
        }
        // The cursor is drawn a second time.
        if (m_rc->BeginScene())
        {
            DrawTimeAttack();
            m_rc->DrawAct(cx, cy, anim, ptr, 2, 0, 1.0f, 0, 0xFFFFFFFF, 1);
            m_rc->EndScene();
        }
        if (!noah::settings::redrawingBackground)
        {
            CheckScreenshot();
            noah::settings::noteBackgroundScreen(noah::settings::BackgroundScreen::Results);
            m_rc->Present();
        }
    }
}
