// battle_player.cpp - the party fighter CBattlePlayer and its twelve
// character classes (BattlePlayer.h).

#include "Common.h"
#include "BattleActor.h"
#include "BattlePlayer.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include "Effect.h"
#include "Wave.h"
#include "3dContext.h"
#include "ArcturusView.h"
#include "Item.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "UI.h"
#include "Magic.h"
#include "Skill.h"
// Non-COMDAT 64.0f shared by ChangeState/StateStep. Declared
// before PlaneConsts.h: the DVD holds 64 before the plane triple.
static const float kPlayer64 = 64.0f;
#include "PlaneConsts.h"

CBattlePlayer::CBattlePlayer()
{
    m_charId = 0;
    m_hpFlash = 0;
    m_bpFlash = 0;
    m_attackKind = 0;
    m_attackSub = 0;
    m_jumpDist = 0;
    m_1DC = 0;
    m_char = NULL;
    m_isParty = 1;
    m_menuId = 0;
}

CBattlePlayer::~CBattlePlayer()
{
}

bool CBattlePlayer::IsHpLow()
{
    if (m_char->m_hp < m_char->m_maxHp / 4)
        return true;
    return false;
}

bool CBattlePlayer::IsBpLow()
{
    if (m_char->m_mp < m_char->m_maxMp / 4)
        return true;
    return false;
}

bool CBattlePlayer::IsNoResumeState()
{
    if (m_savedState == 0x2714 || m_savedState == 0x274B
        || m_savedState == 0x274C || m_savedState == 0x274D
        || m_savedState == 0x274F || m_savedState == 0x275F)
        return true;
    return false;
}

// Slot 18: the battle sprite named by the character record.
void CBattlePlayer::Preload()
{
    m_resName = m_char->m_battleActName;
    m_sprName = m_char->m_battleSprName;
    GetResMgr()->Get(m_resName.c_str());
    GetResMgr()->Get(m_sprName.c_str());
}

// The spark of the equipped shield (one effect per shield, the plain
// leather shield 0x40B; none for an unlisted one) and one of five guard sounds.
void CBattlePlayer::GuardEffect()
{
    std::string& shield = g_itemTable.GetItem(m_char->GetShield())->m_key;

    if (shield == "\xc7\xd5\xc6\xc7")                            // 합판
        SpawnEffect(0x41C);
    else if (shield == "\xbf\xec\xb5\xe7\xbd\xaf\xb5\xe5")       // 우든쉴드
        SpawnEffect(0x414);
    else if (shield == "\xb7\xb9\xb4\xf5\xbd\xaf\xb5\xe5")       // 레더쉴드
        SpawnEffect(0x40B);
    else if (shield == "\xc7\xcf\xc7\xc3\xb7\xd0")               // 하플론
        SpawnEffect(0x41B);
    else if (shield == "\xbd\xba\xc5\xa5\xc5\xd2")               // 스큐텀
        SpawnEffect(0x410);
    else if (shield == "\xc6\xe7\xc5\xb8\xbd\xaf\xb5\xe5")       // 펠타쉴드
        SpawnEffect(0x418);
    else if (shield == "\xb6\xf3\xbf\xee\xb5\xe5\xbd\xaf\xb5\xe5") // 라운드쉴드
        SpawnEffect(0x408);
    else if (shield == "\xbc\xd2\xb5\xe5\xbd\xaf\xb5\xe5")       // 소드쉴드
        SpawnEffect(0x40F);
    else if (shield == "\xb9\xf6\xc5\xac\xb7\xaf")               // 버클러
        SpawnEffect(0x40D);
    else if (shield == "\xbe\xc6\xc0\xcc\xbe\xf0\xbd\xaf\xb5\xe5") // 아이언쉴드
        SpawnEffect(0x412);
    else if (shield == "\xb6\xf3\xc1\xf6\xbd\xaf\xb5\xe5")       // 라지쉴드
        SpawnEffect(0x409);
    else if (shield == "\xb7\xa3\xc5\xcf\xbd\xaf\xb5\xe5")       // 랜턴쉴드
        SpawnEffect(0x40A);
    else if (shield == "\xc4\xab\xc0\xcc\xc6\xae\xbd\xaf\xb5\xe5") // 카이트쉴드
        SpawnEffect(0x416);
    else if (shield == "\xc6\xf7\xc0\xcc\xc1\xf0\xb0\xa1\xb5\xe5") // 포이즌가드
        SpawnEffect(0x419);
    else if (shield == "\xb3\xaa\xc0\xcc\xc6\xae\xbd\xaf\xb5\xe5") // 나이트쉴드
        SpawnEffect(0x407);
    else if (shield == "\xc5\xb8\xbf\xf6\xbd\xaf\xb5\xe5")       // 타워쉴드
        SpawnEffect(0x417);
    else if (shield == "\xb9\xab\xc1\xa6\xc0\xc7\xb9\xe6\xc6\xd0") // 무제의방패
        SpawnEffect(0x40C);
    else if (shield == "\xc4\xab\xbf\xc0\xbd\xba\xbd\xaf\xb5\xe5") // 카오스쉴드
        SpawnEffect(0x415);
    else if (shield == "\xbf\xc0\xb4\xf5\xbd\xaf\xb5\xe5")       // 오더쉴드
        SpawnEffect(0x413);
    else if (shield == "\xbb\xfe\xb8\xd5\xc0\xc7\xb9\xe6\xc6\xd0") // 샤먼의방패
        SpawnEffect(0x40E);
    else if (shield == "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba")       // 아이기스
        SpawnEffect(0x411);
    else if (shield == "\xc6\xf8\xb5\xbf\xc1\xf8\xbe\xd0\xbf\xeb\xb9\xe6\xc6\xd0") // 폭동진압용방패
        SpawnEffect(0x41A);
    switch (Rand(5)) {
    case 0:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xc6\xd0\xb0\xa1\xb5\xe5" "1.wav");
#else
        PlayWave("rmpegard1.wav");
#endif
        break;
    case 1:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xc6\xd0\xb0\xa1\xb5\xe5" "2.wav");
#else
        PlayWave("rmpegard2.wav");
#endif
        break;
    case 2:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xc6\xd0\xb0\xa1\xb5\xe5" "3.wav");
#else
        PlayWave("rmpegard3.wav");
#endif
        break;
    case 3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xc6\xd0\xb0\xa1\xb5\xe5" "4.wav");
#else
        PlayWave("rmpegard4.wav");
#endif
        break;
    case 4:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xc6\xd0\xb0\xa1\xb5\xe5" "5.wav");
#else
        PlayWave("rmpegard5.wav");
#endif
        break;
    }
}

// Slot 4: the timers, the turn gauge and the per-frame movement. The
// dead fighter only holds its pose; at frame 600 of the dead state the
// scarab may revive it.
bool CBattlePlayer::Update()
{
    if (m_state == BATTLE_STATE_DOWN) {
        Slot10();
        m_tick++;
        if (m_tick == 600)
            g_session.ScarabRevive(m_slot, m_isParty);
        return true;
    }
    if (m_shakeTimer > 0)
        m_shakeTimer--;
    if (m_68 > 0)
        m_68--;
    if (m_hitStop > 0) {
        m_hitStop--;
        return true;
    }
    if (m_hitImmuneTicks > 0)
        m_hitImmuneTicks--;
    if (m_hpFlash > 0)
        m_hpFlash--;
    if (m_bpFlash > 0)
        m_bpFlash--;
    if (m_char->m_gauge > 100)
        m_char->m_gauge = 100;
    g_session.ProcessException(m_slot, m_isParty);
    if (m_battleOn && (m_state == 10000 || m_state == 0x2723 || m_state == 0x2724)) {
        m_gauge += g_session.ScaleSpeed(0.35f, m_slot, m_isParty);
        if (g_session.ScaleSpeed(0.35f, m_slot, m_isParty) + m_gauge >= 100.0f &&
            m_gauge < 100.0f) {
            m_turns++;
            g_session.SetTurnFlag(m_char->m_engName.c_str(), m_turns);
        }
        if (m_gauge > 100.0f)
            m_gauge = 100.0f;
        if (m_gauge >= 100.0f && m_state == 10000)
            g_gameFrame->Message(this, 9, m_slot, m_isParty, 0);
    }
    if (m_state == 0x272E) {
        // the leap into the battle: its own fall, with a landing spark
        C3dContext* context;
        float gravity = 0.29f;

        context = (C3dContext*)g_gameFrame->GetContext();

        m_groundY = context->GetGroundHeight(&m_pos);
        if (m_inAir) {
            m_pos.y += m_vel.y;
            m_vel.y += 0.2f * gravity;
            // BUG-BATTLE-046: only land while descending so jumping under a bridge does not clip its underside.
            if (m_vel.y >= 0.0f && context->IsSolid(m_pos)) {
                m_inAir = 0;
                SpawnEffect(0x3F1);
                m_pos.y = m_groundY;
            }
        } else if (m_groundY < m_pos.y + 3.0f)
            m_pos.y = m_groundY;
        else {
            m_inAir = 1;
            m_vel.y = 0.2f * gravity;
        }
    } else if (m_state != 0x273D)
        Fall(m_gravity);
    if (m_state == 0x272E) {
        m_pos.x += m_vel.x;
        m_pos.z += m_vel.z;
        m_vel.x = 0.0f;
        m_vel.z = 0.0f;
    } else
        Integrate();
    Animate();
    int result = StateStep(m_state);
    if (result == 0)
        return false;
    return true;
}

// Slot 15: the animation of each state.
void CBattlePlayer::ChangeState(int state)
{
    CArcturusFrame* frame = g_gameFrame;

    m_shakeTimer = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_gravity = 1.0f;
    switch (state) {
    case 0x2731:
        {
            // the field sprite of the character
            std::string name = m_char->m_engName;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            name = "\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\" + name;
#else
            name = "juyeon\\fild\\" + name;
#endif
            std::string act = name + ".act";
            std::string spr = name + ".spr";
            m_resName = act;
            m_sprName = spr;
            m_inAir = 1;
            SetAnim(0x27, 0, 2);
        }
        break;
    case 0x272E:
        {
            // the leap to (m_destX, m_destZ) at the start of a battle
            std::string name = m_char->m_engName;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            name = "\xc1\xd6\xbf\xac\xb1\xde\\\xc7\xca\xb5\xe5\\" + name;
#else
            name = "juyeon\\fild\\" + name;
#endif
            std::string act = name + ".act";
            std::string spr = name + ".spr";
            m_resName = act;
            m_sprName = spr;
            SetAnim(0x27, 0, 2);
            m_jumpDist = Distance2d(m_destX, m_destZ);
            m_jumpDist /= kPlayer64;
            m_target = g_session.RandomOtherEnemy(m_slot, m_isParty);
            m_inAir = 1;
            m_vel.y = -2.1f;
            m_gauge = (float)Rand(50);
            m_hitImmuneTicks = 2;
            FaceTo(m_destX, m_destZ);
        }
        break;
    case 10000:
        m_inHitReaction = 0;
        SetAnim(0, 8, 2);
        break;
    case 0x274C:
        SetAnim(0, 6, 2);
        m_shakeTimer = 500;
        break;
    case 0x274D:
        m_inHitReaction = 1;
        SetAnim(0xC, 4, 0);
        m_shakeTimer = 1200;
        break;
    case 0x2723:
        SetAnim(0, 6, 2);
        break;
    case 0x271A:
    case 0x2730:
        SetAnim(4, 3, 2);
        break;
    case 0x2711:
        SetAnim(4, 3, 2);
        break;
    case 0x2713:
        if (m_target) {
            CVector back = m_pos - m_target->m_pos;
            back *= 2.0f;
            back += m_pos;
            m_walkTo.Set(back.x, back.y, back.z);
        } else
            m_walkTo.Set(m_pos.x, m_pos.y, m_pos.z);
        SetAnim(4, 3, 2);
        break;
    case 0x2712:
        SetAnim(8, 4, 0);
        break;
    case 0x2714:
    case 0x2715:
    case 0x2716:
    case 0x2717:
        if (m_state != 0x272E) {
            m_savedState = m_state;
            m_savedTick = m_tick;
        }
        m_inHitReaction = 1;
        SetAnim(0xC, 4, 0);
        m_inAir = 1;
        break;
    case 0x2761:
        GuardEffect();
        ShowWord(7, 0, 0, 0);
        m_knockSpeed = -1.0f;
        m_vel.y = -0.5f;
        m_inAir = 1;
        m_savedState = m_state;
        m_savedTick = m_tick;
        SetAnim(0x18, 8, 0);
        break;
    case 0x2724:
        GuardEffect();
        ShowWord(7, 0, 0, 0);
        m_knockSpeed = -1.0f;
        m_vel.y = -0.5f;
        m_inAir = 1;
        SetAnim(0x10, 6, 0);
        break;
    case 0x2725:
        m_knockSpeed = -2.0f;
        m_vel.y = -1.2f;
        m_inAir = 1;
        SetAnim(0x10, 6, 0);
        break;
    case 0x2726:
        m_knockSpeed = -2.1f;
        m_vel.y = -2.1f;
        m_inAir = 1;
        SetAnim(0x10, 6, 0);
        break;
    case 0x2736:
    case 0x2737:
    case 0x2738:
    case 0x2739:
        SetAnim(0x14, 8, 0);
        break;
    case 0x273A:
        m_inHitReaction = 1;
        SetAnim(0x18, 8, 0);
        break;
    case 0x271D:
        SetAnim(0x24, 8, 0);
        break;
    case 0x273D:
        SetAnim(0x28, 8, 0);
        break;
    case 0x273E:
        m_inAir = 1;
        SetAnim(0x2C, 8, 0);
        break;
    case 0x273F:
        SetAnim(0x30, 8, 2);
        break;
    case 0x2740:
        SetAnim(0x30, 8, 2);
        break;
    case 0x271B:
    case 0x271C:
        SetAnim(0x34, 8, 0);
        if (state == 0x271B) {
            m_vel.y = -2.0f;
            m_knockSpeed /= 1.5f;
            m_inAir = 1;
        }
        break;
    case 0x2741:
    case 0x2742:
        SetAnim(0x38, 5, 0);
        break;
    case 0x2743:
    case 0x2744:
        SetAnim(0x3C, 5, 0);
        break;
    case 0x271E:
    case 0x271F:
        SetAnim(0x40, 8, 0);
        break;
    case 0x2745:
    case 0x2746:
        SetAnim(0x44, 8, 0);
        break;
    case 0x2720:
    case 0x2721:
        SetAnim(0x48, 10, 0);
        break;
    case 0x2747:
        SetAnim(0x4C, 10, 0);
        break;
    case 0x2748:
        SetAnim(0x1C, 12, 0);
        break;
    case 0x2749:
        SetAnim(0x20, 15, 0);
        break;
    case 0x275F:
        m_animDone = 1;
        m_endRule = 0;
        m_tint = (m_tint & 0xFF000000) + 0x665051;
        break;
    case 0x274F:
        m_animDone = 1;
        m_endRule = 0;
        break;
    case 0x274B:
        m_animDone = 1;
        m_endRule = 0;
        m_tint = (m_tint & 0xFF000000) + 0x33FF;
        m_shakeTimer = 1200;
        break;
    case 0x2718:
        g_session.SetDeathFlag(m_char->m_engName.c_str());
        SetAnim(0x40, 3, 0);
        break;
    case 0x2760:
        g_session.SetStatus(m_char, 0x80, 1);
        g_session.UpdateBattleSpeeds();
        break;
    }
    SetState(state);
}

// Slot 7: the per-frame step of each state. Returns 0 when the fighter is gone for good.
int CBattlePlayer::StateStep(int state)
{
    float dist;                 // 0x2711: the attack reach
    CBattleActor* foe;          // 10000: the auto-counter target
    CBattleActor* enemy;        // the nearest enemy
    CBattleActor* attacker;     // 0x2723: the auto-counter target
    CArcturusEffect* glow;      // 0x273F

    switch (state) {
    case 0x2731:
        if (!m_inAir)
            ChangeState(10000);
        break;
    case 0x272E:
        {
            // BUG-BATTLE-046: compare against float jumpDist so leaps under 64 units do not overshoot their validated destination.
            float step = m_jumpDist >= 0.0f ? m_jumpDist : -m_jumpDist;
            float rem = Distance2d(m_destX, m_destZ);
            if (step > 0.0f && rem > 0.05f)
                Walk(rem < step ? rem : step);
            if (m_inAir) {
                if (m_vel.y < -1.0f)
                    m_frame = 0;
                else if (m_vel.y > 0.3f)
                    m_frame = 2;
                else
                    m_frame = 1;
            }
        }
        m_hitImmuneTicks = 2;
        if (!m_inAir && m_tick > kPlayer64) {
            // BUG-BATTLE-046: ensure the landing spot is clear before normal collision resumes.
            C3dContext* context = (C3dContext*)g_gameFrame->GetContext();
            CVector probe(m_pos.x, m_pos.y - 1.0f, m_pos.z);
            if (context->TestPoint(probe) != 0) {
                float gy = context->GetGroundHeightNear(m_destX, m_destZ, m_pos.y);
                if (context->TestPoint(CVector(m_destX, gy - 1.0f, m_destZ)) == 0) {
                    m_pos.Set(m_destX, gy, m_destZ);
                    m_groundY = gy;
                } else {
                    context->PushOutOfModel(&probe);
                    if (context->TestPoint(probe) == 3)
                        context->SlideOutOfCell(&probe);
                    if (context->TestPoint(probe) == 0) {
                        m_pos.x = probe.x;
                        m_pos.z = probe.z;
                        m_groundY = context->GetGroundHeightNear(m_pos.x, m_pos.z, m_pos.y);
                        m_pos.y = m_groundY;
                    }
                }
            }
            // landed: the camera stops following the leap
            ((CArcturusView*)GetFrame()->GetView())->m_follow = NULL;
            ChangeState(10000);
        }
        break;
    case 0x2761:
        if (m_tick > 45) {
            ChangeState(m_savedState);
            m_tick = m_savedTick;
        }
        break;
    case 0x274F:
        m_shakeTimer = 2;
        if (m_tick > 300) {
            ChangeState(10000);
            m_shakeTimer = 0;
        }
        break;
    case 0x275F:
        if (m_tick > 1200)
            ChangeState(10000);
        break;
    case 0x274B:
        if (m_tick > 1200)
            ChangeState(10000);
        break;
    case 0x2750:
        if (m_tick > 120) {
            ChangeState(0x2760);
            m_visible = 0;
        }
        if (m_tick < 2) {
            m_68 = 0xFFFFFFFF;
            m_tint = (m_tint & 0xFF000000) + 0xFFFF00;
        } else {
            m_scaleY += 0.019f * m_scaleY;
            AddTint(-6, 0, 0, 0);
        }
        break;
    case 0x274C:
        if (m_tick > 500)
            ChangeState(10000);
        m_gauge = 1.0f;
        break;
    case 0x274D:
        if (m_tick > 60)
            ChangeState(0x274C);
        m_gauge = 1.0f;
        break;
    case 10000:
        m_target = g_session.NearestEnemy(m_slot, m_isParty);
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick % 5 == 0 && m_turns > 0 && m_gauge >= 25.0f && m_gauge <= 75.0f) {
            // the auto-counter
            foe = g_session.PartyCounterTarget(m_slot);
            if (foe) {
                m_target = foe;
                m_attackKind = 1;
                m_attackSub = 2;
                m_gauge -= 25.0f;
                ChangeState(0x2712);
            }
        }
        break;
    case 0x2711:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0 || m_tick == 1)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav");
#else
            PlayWave("darigi.wav");
#endif
        if (m_stuckTicks > 55 || (m_tick > 300 && m_bounced)) {
            m_gauge = 50.0f;
            ChangeState(10000);
            break;
        }
        FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        dist = g_session.AttackReach(m_slot, m_isParty);
        if (m_target->Distance2d(m_pos.x, m_pos.z) <= dist - dist / 5.0f)
            ChangeState(0x2712);
        break;
    case 0x271A:
        if (m_tick % 20 == 0 || m_tick == 1)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav");
#else
            PlayWave("darigi.wav");
#endif
        FaceTo(m_destX, m_destZ);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (Distance2d(m_destX, m_destZ) < Rand(100) / 100.0f + 2.0f
            || m_stuckTicks > 55 || (m_tick > 300 && m_bounced))
            ChangeState(10000);
        break;
    case 0x2730:
        if (!m_walkTarget) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0 || m_tick == 1)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav");
#else
            PlayWave("darigi.wav");
#endif
        // BUG-BATTLE-003: move2 passes the destination's x coordinate twice instead of (x, z).
        FaceTo(m_walkTarget->m_pos.x, m_walkTarget->m_pos.z);
        Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        if (Distance2d(m_walkTarget->m_pos.x, m_walkTarget->m_pos.z) < 2.0f
            || m_stuckTicks > 55 || (m_tick > 300 && m_bounced))
            ChangeState(10000);
        break;
    case 0x2713:
        if (m_tick > 35 || Distance2d(m_walkTo.x, m_walkTo.z) < 5.0f) {
            ChangeState(10000);
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2.wav");
#else
            PlayWave("darigi.wav");
#endif
        FaceTo(m_walkTo.x, m_walkTo.z);
        Walk(g_session.ScaleSpeed(0.8f, m_slot, m_isParty));
        break;
    case 0x2723:
        if (m_gauge >= 25.0f && m_tick % 5 == 0) {
            attacker = g_session.PartyCounterTarget(m_slot);
            if (attacker) {
                m_target = attacker;
                m_attackKind = 2;
                m_attackSub = 2;
                m_gauge -= 25.0f;
                ChangeState(0x2712);
                break;
            }
        }
        enemy = g_session.NearestEnemy(m_slot, m_isParty);
        if (enemy) {
            m_target = enemy;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (m_gauge == 100.0f)
            ChangeState(10000);
        break;
    case 0x2724:
    case 0x2725:
    case 0x2726:
        m_knockSpeed /= 1.05f;
        Walk(m_knockSpeed);
        if (state == 0x2724) {
            if (m_tick > 15)
                ChangeState(0x273A);
        } else if (state == 0x2725) {
            if (m_tick > 15)
                ChangeState(0x2739);
        } else if (state == 0x2726) {
            if (m_tick > 18)
                ChangeState(0x271C);
        }
        break;
    case 0x273A:
        m_knockSpeed /= 1.05f;
        Walk(m_knockSpeed);
        if (m_tick > 20)
            ChangeState(10000);
        break;
    case 0x273D:
        if (m_tick > 10) {
            m_knockSpeed *= 1.2f;
            ChangeState(0x273E);
        }
        break;
    case 0x273E:
        m_knockSpeed /= 1.05f;
        Walk(m_knockSpeed);
        if (m_tick > 10)
            ChangeState(0x2744);
        break;
    case 0x2714:
    case 0x2715:
    case 0x2716:
    case 0x2717:
        m_knockSpeed /= 1.05f;
        Walk(m_knockSpeed);
        if ((m_tick == 1 || m_bounced) &&
            (m_savedState == 0x2714 || m_savedState == 0x2715 || m_savedState == 0x2716
             || m_savedState == 0x2717 || m_savedState == 0x2736 || m_savedState == 0x2737
             || m_savedState == 0x2738)) {
            // hit again while still reeling: knocked down
            ChangeState(0x2738);
            m_inAir = 1;
        }
        if (m_state == 0x2714) {
            if (m_tick > 20) {
                if (IsNoResumeState())
                    ChangeState(10000);
                else {
                    ChangeState(m_savedState);
                    m_tick = m_savedTick;
                }
            }
        } else if (m_state == 0x2715) {
            if (m_tick > 20)
                ChangeState(0x2736);
        } else if (m_state == 0x2716) {
            if (m_tick > 20)
                ChangeState(0x2737);
        } else if (m_state == 0x2717) {
            if (m_tick > 10) {
                // BUG-BATTLE-041: the heavy-hit stun guard reads the record indexed by the battle slot.
                if (m_char && m_char->m_flag6FC)
                    ChangeState(0x2737);
                else
                    ChangeState(0x2738);
            }
        }
        break;
    case 0x271D:
        if (!m_inAir)
            ChangeState(0x271B);
        Walk(m_knockSpeed);
        if (m_bounced)
            ChangeState(0x273D);
        break;
    case 0x271B:
    case 0x271C:
        if (!m_inAir) {
            if (m_state == 0x271B)
                ChangeState(0x271E);
            else if (m_state == 0x271C)
                ChangeState(0x271F);
        }
        Walk(m_knockSpeed);
        if (m_bounced)
            ChangeState(0x273D);
        break;
    case 0x2736:
    case 0x2737:
        m_knockSpeed /= 1.1f;
        Walk(m_knockSpeed);
        if (m_state == 0x2736) {
            if (m_tick > 20)
                ChangeState(10000);
        } else if (m_state == 0x2737) {
            if (m_tick > 12)
                ChangeState(0x2741);
        }
        if (m_bounced)
            ChangeState(0x273D);
        break;
    case 0x2738:
    case 0x2739:
        m_knockSpeed /= 1.1f;
        Walk(m_knockSpeed);
        if (m_vel.y >= 0.0f) {
            if (m_state == 0x2738)
                ChangeState(0x271D);
            else if (m_state == 0x2739)
                ChangeState(0x2742);
        }
        if (m_bounced)
            ChangeState(0x273D);
        break;
    case 0x2741:
    case 0x2742:
        m_knockSpeed /= 1.1f;
        Walk(m_knockSpeed);
        if (m_state == 0x2741) {
            if (m_tick > 10)
                ChangeState(0x2743);
        } else if (m_state == 0x2742) {
            if (m_tick > 10)
                ChangeState(0x2744);
        }
        break;
    case 0x2743:
    case 0x2744:
        m_knockSpeed /= 1.1f;
        Walk(m_knockSpeed);
        if (m_state == 0x2743) {
            if (m_tick > 10)
                ChangeState(0x2745);
        } else if (m_state == 0x2744) {
            if (m_tick > 10)
                ChangeState(0x2746);
        }
        break;
    case 0x2745:
    case 0x2746:
        if (m_state == 0x2745) {
            if (m_tick > 60)
                ChangeState(0x2747);
        } else if (m_state == 0x2746) {
            if (m_tick > 30)
                ChangeState(0x2747);
        }
        break;
    case 0x2747:
        if (m_tick > 20)
            ChangeState(10000);
        break;
    case 0x271E:
    case 0x271F:
        if (m_state == 0x271E) {
            if (m_tick > 60)
                ChangeState(0x2720);
        } else if (m_state == 0x271F) {
            if (m_tick > 30)
                ChangeState(0x2721);
        }
        break;
    case 0x2720:
    case 0x2721:
        if (m_state == 0x2720) {
            if (m_tick > 15)
                ChangeState(0x273F);
        } else if (m_state == 0x2721) {
            if (m_tick > 15)
                ChangeState(10000);
        }
        break;
    case 0x273F:
        if (m_tick == 1) {
            glow = SpawnEffect(0x3FE);
            glow->m_relPos.y = -15.0f;
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2748:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame() && g_session.GetItemCount(m_skillId) > 0)
            g_session.ThrowItem(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2749:
        if (m_tick > 150)
            ChangeState(10000);
        break;
    case 0x274A:
        if (m_tick > 5)
            ChangeState(10000);
        break;
    case 0x2718:
        if (!m_battleOn)
            return 1;
        if (!m_inAir && m_tick > 20)
            ChangeState(0x2760);
        break;
    case 0x2760:
        if (!m_battleOn)
            return 1;
        if (m_tick > 23) {
            ChangeState(BATTLE_STATE_DOWN);
            return 0;
        }
        break;
    }
    return 1;
}

// Slot 6: the base drawing, and the pick box in the target-choice views.
void CBattlePlayer::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;
    CBattleActor::Draw(rc, view);
    if (GetFrame()->m_game.m_battleView == 2 || GetFrame()->m_game.m_battleView == 3)
        DrawPickBox(rc, view);
}

// Slot 5: the hits (0x2712 melee, 0x2742, 0x2748, 0x274D split hit), the
// battle commands (0x2727) and the status messages. A guarding member
// (0x2723/0x2724) parries a hit below 30% of max HP + max MP and halves
// the rest. The damage comes off MP first; status bit 0x40 keeps the
// member at 1 HP.
void CBattlePlayer::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x273E:
        m_skillId = a;
        break;
    case 0x2747:
        if (IsOutOfAction())
            break;
        ChangeState(0x274F);
        break;
    case 0x2749:
        if (IsOutOfAction())
            break;
        ChangeState(0x2750);
        break;
    case 0x274A:
        if (IsOutOfAction())
            break;
        ChangeState(0x275F);
        break;
    case 0x2750:
        if (IsOutOfAction())
            break;
        ChangeState(0x2762);
        break;
    case 0x274C:
        m_reflectMagic = a;
        break;
    case 0x274B:
        m_blockMagic = a;
        break;
    case 0x2751:
        if (IsOutOfAction())
            break;
        ChangeState(0x2763);
        break;
    case 0x2739:
        if (IsOutOfAction())
            break;
        // BUG-BATTLE-008: the knock-out message restarts a death already under way.
        if (m_state == 0x2718)
            break;
        m_char->m_mp = 0;
        m_char->m_hp = 0;
        ChangeState(0x2718);
        break;
    case 0x274E:
        if (IsOutOfAction())
            break;
        ChangeState(0x2761);
        break;
    case 0x274F:
        if (m_char->m_hp < m_char->m_maxHp) {
            m_char->m_hp += a;
            if (m_char->m_hp > m_char->m_maxHp)
                m_char->m_hp = m_char->m_maxHp;
        } else {
            m_char->m_mp += a;
            if (m_char->m_mp > m_char->m_maxMp)
                m_char->m_mp = m_char->m_maxMp;
        }
        break;
    case 0x274D: {
        if (IsOutOfAction())
            break;
        if (m_state == 0x2718 && msg == 0x2748)
            break;
        if (m_hitImmuneTicks)
            break;
        int mpDamage = a;
        int hpDamage = b;
        if (m_state == 0x2723 || m_state == 0x2724) {
            if (mpDamage + hpDamage < (m_char->m_maxMp + m_char->m_maxHp) * 3 / 10) {
                if (from) {
                    m_target = from;
                    FaceTo(from->m_pos.x, from->m_pos.z);
                }
                m_rot.y += (float)(Rand(80) - 40);
                m_hitStop = 10;
                m_hitImmuneTicks = 1;
                g_session.AddGauge(m_slot, 20);
                ChangeState(0x2724);
                sender->Message(this, 0x2714, 0, 0, 0);
            } else {
                g_session.SetStatus(m_char, 8, 0);
                mpDamage /= 2;
                hpDamage /= 2;
                m_68 = 10;
                m_hitStop = 15;
                m_hitImmuneTicks = 1;
                if (from) {
                    FaceTo(from->m_pos.x, from->m_pos.z);
                    m_rot.y += (float)(Rand(80) - 40);
                }
                if (mpDamage + hpDamage < (m_char->m_maxMp + m_char->m_maxHp) * 4 / 10)
                    ChangeState(0x2725);
                else
                    ChangeState(0x2726);
                if (sender)
                    sender->Message(this, 0x2713, a + b, 0, 0);
                if (m_char->m_mp == 0) {
                    m_char->m_hp -= mpDamage + hpDamage;
                    if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                        m_char->m_hp = 1;
                    if (m_char->m_hp <= 0) {
                        m_char->m_hp = 0;
                        ChangeState(0x2718);
                    }
                } else {
                    m_char->m_mp -= mpDamage;
                    if (m_char->m_mp <= 0) {
                        // MP exactly 0 drops hpDamage (bug).
                        if (m_char->m_mp < 0) {
                            m_char->m_hp += m_char->m_mp;
                            m_char->m_hp -= hpDamage;
                            if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                                m_char->m_hp = 1;
                            if (m_char->m_hp <= 0) {
                                m_char->m_hp = 0;
                                ChangeState(0x2718);
                            }
                        }
                        m_char->m_mp = 0;
                    } else {
                        m_char->m_hp -= hpDamage;
                        if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                            m_char->m_hp = 1;
                        if (m_char->m_hp <= 0) {
                            m_char->m_hp = 0;
                            ChangeState(0x2718);
                        }
                    }
                }
                m_bpFlash = 0;
                m_hpFlash = 0;
                g_session.AddGauge(m_slot, 30);
            }
            SpawnEffect(0xCE);
        } else {
            g_session.SetStatus(m_char, 8, 0);
            m_68 = 10;
            m_hitStop = 15;
            m_hitImmuneTicks = 1;
            if (from) {
                FaceTo(from->m_pos.x, from->m_pos.z);
                m_rot.y += (float)(Rand(80) - 40);
            }
            if (mpDamage + hpDamage < (m_char->m_maxMp + m_char->m_maxHp) / 10) {
                ChangeState(0x2714);
                m_savedState = 10000;
            } else if (mpDamage + hpDamage < (m_char->m_maxMp + m_char->m_maxHp) / 5)
                ChangeState(0x2715);
            else if (mpDamage + hpDamage < (m_char->m_maxMp + m_char->m_maxHp) * 4 / 10)
                ChangeState(0x2716);
            else
                ChangeState(0x2717);
            if (m_state == 0x2714) {
                m_knockSpeed = -1.8f;
                m_vel.y = -1.3f;
            } else if (m_state == 0x2715) {
                m_knockSpeed = -2.0f;
                m_vel.y = -1.6f;
            } else if (m_state == 0x2716) {
                m_knockSpeed = -2.15f;
                m_vel.y = -1.9f;
            } else if (m_state == 0x2717) {
                m_knockSpeed = -2.3f;
                m_vel.y = -2.1f;
            }
            if (sender)
                sender->Message(this, 0x2713, a + b, 0, 0);
            if (m_char->m_mp == 0) {
                m_char->m_hp -= mpDamage + hpDamage;
                if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                    m_char->m_hp = 1;
                if (m_char->m_hp <= 0) {
                    m_char->m_hp = 0;
                    ChangeState(0x2718);
                }
            } else {
                m_char->m_mp -= mpDamage;
                if (m_char->m_mp <= 0) {
                    // MP exactly 0 drops hpDamage (bug).
                    if (m_char->m_mp < 0) {
                        m_char->m_hp += m_char->m_mp;
                        m_char->m_hp -= hpDamage;
                        if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                            m_char->m_hp = 1;
                        if (m_char->m_hp <= 0) {
                            m_char->m_hp = 0;
                            ChangeState(0x2718);
                        }
                    }
                    m_char->m_mp = 0;
                } else {
                    m_char->m_hp -= hpDamage;
                    if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                        m_char->m_hp = 1;
                    if (m_char->m_hp <= 0) {
                        m_char->m_hp = 0;
                        ChangeState(0x2718);
                    }
                }
            }
            m_bpFlash = 0;
            m_hpFlash = 0;
            g_session.AddGauge(m_slot, 30);
        }
        break;
    }
    case 0x2712:
    case 0x2742:
    case 0x2748:
        if (IsOutOfAction())
            break;
        if (m_state == 0x2718 && msg == 0x2748)
            break;
        if (m_hitImmuneTicks)
            break;
        if ((m_state == 0x2723 || m_state == 0x2724) && msg == 0x2712) {
            int damage = a;
            if (damage < (m_char->m_maxMp + m_char->m_maxHp) * 3 / 10) {
                if (from) {
                    m_target = from;
                    FaceTo(from->m_pos.x, from->m_pos.z);
                }
                m_rot.y += (float)(Rand(80) - 40);
                m_hitStop = 10;
                m_hitImmuneTicks = 1;
                g_session.AddGauge(m_slot, 20);
                ChangeState(0x2724);
                if (msg == 0x2712)
                    sender->Message(this, 0x2714, 0, 0, 0);
            } else {
                g_session.SetStatus(m_char, 8, 0);
                damage /= 2;
                m_68 = 10;
                m_hitStop = 15;
                m_hitImmuneTicks = 1;
                if (msg == 0x2742 || msg == 0x2748)
                    ShowDamage(damage, 1, 0, 0, 0, 0, 0);
                if (from) {
                    FaceTo(from->m_pos.x, from->m_pos.z);
                    m_rot.y += (float)(Rand(80) - 40);
                }
                if (damage < (m_char->m_maxMp + m_char->m_maxHp) * 4 / 10)
                    ChangeState(0x2725);
                else
                    ChangeState(0x2726);
                if (c == 1 && msg == 0x2712)
                    m_knockSpeed = 0.0f;
                else if (c == 2 && msg == 0x2712) {
                    m_knockSpeed = -5.0f;
                    m_hitStop = 0;
                }
                if (sender)
                    sender->Message(this, 0x2713, a, 0, 0);
                if (m_char->m_mp == 0) {
                    m_char->m_hp -= damage;
                    if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                        m_char->m_hp = 1;
                    if (m_char->m_hp <= 0) {
                        m_char->m_hp = 0;
                        ChangeState(0x2718);
                    }
                } else {
                    m_char->m_mp -= damage;
                    if (m_char->m_mp <= 0) {
                        m_char->m_hp += m_char->m_mp;
                        if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                            m_char->m_hp = 1;
                        if (m_char->m_hp <= 0) {
                            m_char->m_hp = 0;
                            ChangeState(0x2718);
                        }
                        m_char->m_mp = 0;
                    }
                }
                m_bpFlash = 0;
                m_hpFlash = 0;
                g_session.AddGauge(m_slot, 30);
            }
            SpawnEffect(0xCE);
        } else {
            g_session.SetStatus(m_char, 8, 0);
            int damage = a;
            m_68 = 10;
            m_hitStop = 15;
            m_hitImmuneTicks = 1;
            if (msg == 0x2742 || msg == 0x2748)
                ShowDamage(damage, 1, 0, 0, 0, 0, 0);
            if (from) {
                FaceTo(from->m_pos.x, from->m_pos.z);
                m_rot.y += (float)(Rand(80) - 40);
            }
            if (damage < (m_char->m_maxMp + m_char->m_maxHp) / 10) {
                ChangeState(0x2714);
                m_savedState = 10000;
            } else if (damage < (m_char->m_maxMp + m_char->m_maxHp) / 5)
                ChangeState(0x2715);
            else if (damage < (m_char->m_maxMp + m_char->m_maxHp) * 4 / 10)
                ChangeState(0x2716);
            else
                ChangeState(0x2717);
            if (m_state == 0x2714) {
                m_knockSpeed = -1.8f;
                m_vel.y = -1.3f;
            } else if (m_state == 0x2715) {
                m_knockSpeed = -2.0f;
                m_vel.y = -1.6f;
            } else if (m_state == 0x2716) {
                m_knockSpeed = -2.15f;
                m_vel.y = -1.9f;
            } else if (m_state == 0x2717) {
                m_knockSpeed = -2.3f;
                m_vel.y = -2.1f;
            }
            if (c == 1 && msg == 0x2712)
                m_knockSpeed = 0.0f;
            else if (c == 2 && msg == 0x2712) {
                m_knockSpeed = -5.0f;
                m_hitStop = 0;
            }
            if (sender)
                sender->Message(this, 0x2713, a, 0, 0);
            if (m_char->m_mp == 0) {
                m_char->m_hp -= damage;
                if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                    m_char->m_hp = 1;
                if (m_char->m_hp <= 0) {
                    m_char->m_hp = 0;
                    ChangeState(0x2718);
                }
            } else {
                m_char->m_mp -= damage;
                if (m_char->m_mp <= 0) {
                    m_char->m_hp += m_char->m_mp;
                    if ((m_char->m_status & 0x40) && m_char->m_hp <= 0)
                        m_char->m_hp = 1;
                    if (m_char->m_hp <= 0) {
                        m_char->m_hp = 0;
                        ChangeState(0x2718);
                    }
                    m_char->m_mp = 0;
                }
            }
            m_bpFlash = 0;
            m_hpFlash = 0;
            g_session.AddGauge(m_slot, 30);
        }
        if (msg == 0x2742) {
            m_shakeTimer = 30;
            m_hitStop = 30;
            m_hitImmuneTicks = 1;
        }
        break;
    case 0x2713:
        if (m_state == 0x2718 || m_state == 0x272B)
            break;
        m_hitStop = 15;
        switch (m_attackSub) {
        case 2:
            ShowWord(8, 0, 0, 0);
            break;
        }
        g_gameFrame->Message(NULL, 4, 3, 7, 0);
        g_session.HitEffect(m_slot, m_isParty, from);
        break;
    case 0x2728:
        m_destX = *(float*)a;
        m_destZ = *(float*)b;
        break;
    case 0x271E: {
        m_pos.x = m_destX;
        m_pos.z = m_destZ;
        C3dContext* context = (C3dContext*)g_gameFrame->GetContext();
        m_groundY = context->GetGroundHeight(&m_pos);
        m_pos.y = m_groundY;
        break;
    }
    case 0x271C:
        break;
    case 0x2722:
        m_char->m_hp = m_char->m_maxHp;
        m_hpFlash = 100;
        break;
    case 0x271F:
        m_char->m_mp = m_char->GetMaxBp();
        m_bpFlash = 100;
        break;
    case 0x2723:
        m_char->m_mp += a;
        if (m_char->m_mp > m_char->GetMaxBp()) {
            m_char->m_mp = m_char->GetMaxBp();
            m_bpFlash = 100;
        }
        break;
    case 0x2740:
        ShowWord(5, 0, 0, 0);
        break;
    case 0x273F:
        ShowWord(4, 0, 0, 0);
        break;
    case 0x2741:
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        ShowCaption("\xc0\xe5\xc2\xf8\xb5\xc8 \xb9\xab\xb1\xe2\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");  // 장착된 무기가 없습니다
#else
        ShowCaption(Translate("\xc0\xe5\xc2\xf8\xb5\xc8 \xb9\xab\xb1\xe2\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9"));  // 장착된 무기가 없습니다
#endif
        break;
    case 0x2743:
        m_1DC++;
        if (m_state == 10000) {
            if (from != this && from)
                FaceTo(from->m_pos.x, from->m_pos.z);
            ChangeState(0x2749);
        }
        break;
    case 0x2744:
        if (m_1DC)
            m_1DC--;
        // BUG-BATTLE-042: releasing the hold tests a constant instead of the hold state.
        if (m_1DC == 0 && m_state == 0x2749)
            ChangeState(0x274A);
        break;
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 0) {
            if (g_session.HasWeapon(m_slot)) {
                if (c == 1) {
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate.
                    ShowCaption("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd");  // 필살공격
#else
                    ShowCaption(Translate("\xc7\xca\xbb\xec\xb0\xf8\xb0\xdd"));  // 필살공격
#endif
                    m_char->m_gauge = 0;
                }
                m_attackKind = 0;
                m_attackSub = 0;
                ChangeState(0x2711);
            } else {
                ChangeState(10000);
                Message(NULL, 0x2741, 0, 0, 0);
            }
        } else if (command == 1) {
            m_gauge = 50.0f;
            ChangeState(0x2723);
        } else if (command == 2) {
            ChangeState(0x271A);
        } else if (command == 3) {
            ChangeState(0x2748);
        } else if (command == 4) {
        } else if (command == 5) {
        } else
            CBattleActor::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattleActor::Message(sender, msg, a, b, c);
        break;
    }
}

// Slot 10: count m_68 down and keep the frame inside the action. The
// leap into the battle (0x272E) uses the second direction set at 0x20.
void CBattlePlayer::Slot10()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir;

    if (m_68 > 0)
        m_68--;
    if (m_state == 0x272E) {
        dir = PickDirectionB(m_rot.y);
        m_action = dir + 0x20;
    } else {
        dir = PickDirection(m_rot.y);
        m_action = m_baseAction + dir;
    }
    if (m_frame >= act->GetFrameCount(m_action))
        m_frame = act->GetFrameCount(m_action) - 1;
}

// Slot 8: the sprite frame. The leap counts its own ticks; every other
// state steps the frame by the end rule. Then the footstep sounds.
void CBattlePlayer::Animate()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir;

    if (m_state == 0x272E) {
        dir = PickDirectionB(m_rot.y);
        m_baseAction = 0x20;
        m_action = m_baseAction + dir;
        m_tick++;
    } else {
        AdvanceFrame();
        dir = PickDirection(m_rot.y);
        m_action = m_baseAction + dir;
    }
    if (m_frame >= act->GetFrameCount(m_action))
        m_frame = act->GetFrameCount(m_action) - 1;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

// ---------------------------------------------------------------------
// CBattleSizz2 (Act 2 Sizz)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSizz2, "battlesizz2")

CBattleSizz2::CBattleSizz2()
{
    m_menuId = 0;
}

CBattleSizz2::~CBattleSizz2()
{
}

// Slot 15: the battle sprite and animation of each state. The casts use
// the spell sprite of the equipped weapon type (Get(7): 1 dagger,
// 0 sword); another type keeps the battle sprite.
void CBattleSizz2::ChangeState(int state)
{
    m_hitKind = 0;
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case 10000:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 8, 2);
        break;
    case 0x2722:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2759:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 0);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xd6\xc0\xe5\xc6\xc4.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xd6\xc0\xe5\xc6\xc4.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\ssjapa.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\ssjapa.spr";
#endif
        SetAnim(0, 2, 0);
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 0);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb4\xdc\xc0\xe5\xc6\xf7_\xc0\xe5\xb0\xcb.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb4\xdc\xc0\xe5\xc6\xf7_\xc0\xe5\xb0\xcb.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\dajapo_jasw.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\dajapo_jasw.spr";
#endif
        SetAnim(0, 2, 0);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb4\xdc\xc0\xe5\xc6\xf7_\xc0\xe5\xb0\xcb.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb4\xdc\xc0\xe5\xc6\xf7_\xc0\xe5\xb0\xcb.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\dajapo_jasw.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\dajapo_jasw.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x2727:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.wav");
#else
        PlayWave("mabpredy.wav");
#endif
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 8, 0);
        break;
    case 0x2728:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.wav");
#else
        PlayWave("mabpredy.wav");
#endif
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 8, 0);
        break;
    case 0x2729:
    case 0x2762:
        if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 1) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xb4\xdc\xb0\xcb_\xbd\xc3\xc1\xee" "2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xb4\xdc\xb0\xcb_\xbd\xc3\xc1\xee" "2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\mabp_dirk_sizz2.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\mabp_dirk_sizz2.spr";
#endif
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 0) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xc0\xe5\xb0\xcb_\xbd\xc3\xc1\xee" "2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xc0\xe5\xb0\xcb_\xbd\xc3\xc1\xee" "2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\mabp_jasw_sizz2.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\mabp_jasw_sizz2.spr";
#endif
        }
        SetAnim(0, 8, 0);
        break;
    case 0x272A:
        if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 1) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xb4\xdc\xb0\xcb_\xbd\xc3\xc1\xee" "2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xb4\xdc\xb0\xcb_\xbd\xc3\xc1\xee" "2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\mabp_dirk_sizz2.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\mabp_dirk_sizz2.spr";
#endif
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 0) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xc0\xe5\xb0\xcb_\xbd\xc3\xc1\xee" "2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xc0\xe5\xb0\xcb_\xbd\xc3\xc1\xee" "2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\mabp_jasw_sizz2.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\mabp_jasw_sizz2.spr";
#endif
        }
        SetAnim(0, 8, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "2_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "2_1.spr";
#else
        m_resName = "juyeon\\snripozz\\sizz2_1.act";
        m_sprName = "juyeon\\snripozz\\sizz2_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattleSizz::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the attack, the casts and the two weapon specials of the
// full-gauge attack (0x2722: sword 0x2752 -> 0x2754 skill 0x5F, dagger
// 0x2751 skill 0x60, else the plain attack 0x2712).
int CBattleSizz2::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x2727:
    case 0x2728:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            g_gameFrame->Message(this, 10, 100, 0, 0);
            switch (g_magicTable.GetMagicTypeInfo(m_skillId)->element) {
            case 1:
                SpawnEffect(0xF1);
                g_gameFrame->Message(NULL, 0xC, 0xF1, 0, 0);
                break;
            case 2:
                SpawnEffect(0xD2);
                g_gameFrame->Message(NULL, 0xC, 0xD2, 0, 0);
                break;
            case 3:
                SpawnEffect(0xE3);
                g_gameFrame->Message(NULL, 0xC, 0xE3, 0, 0);
                break;
            case 4:
                SpawnEffect(0x102);
                g_gameFrame->Message(NULL, 0xC, 0x102, 0, 0);
                break;
            }
            if (m_state == 0x2727)
                ChangeState(0x2729);
            else
                ChangeState(0x272A);
        }
        break;
    case 0x2722:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            switch (g_itemTable.m_items[m_char->GetWeapon()]->Get(7)) {
            case 0:
                ChangeState(0x2752);
                break;
            case 1:
                ChangeState(0x2751);
                break;
            default:
                ChangeState(0x2712);
                break;
            }
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            m_skillId = 0x60;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone)
            ChangeState(0x2754);
        break;
    case 0x2754:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            m_skillId = 0x5F;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    default:
        return CBattleSizz::StateStep(state);
    }
    return 1;
}

// Slot 5: the battle command 0x2727. A spell (9) is cast at once
// (0x2729); a full-gauge attack empties the gauge and goes to the weapon
// special (0x2722).
void CBattleSizz2::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 9) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2729);
        } else if (command == 0 && c == 1) {
            m_char->m_gauge = 0;
            ChangeState(0x2722);
        } else
            CBattleSizz::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattleSizz::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleSizz
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleSizz, "battlesizz")

CBattleSizz::CBattleSizz()
{
    m_menuId = 0;
    m_1F8 = 0;
}

CBattleSizz::~CBattleSizz()
{
}

// Slot 15: the casts use Sizz's spell sprite, the victory pose one of
// two at random; everything else reloads the battle sprite.
void CBattleSizz::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case 0x2727:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.wav");
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.spr";
#else
        PlayWave("mabpredy.wav");
        m_resName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.spr";
#endif
        SetAnim(0, 7, 0);
        break;
    case 0x2728:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.wav");
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.spr";
#else
        PlayWave("mabpredy.wav");
        m_resName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.spr";
#endif
        SetAnim(0, 7, 0);
        break;
    case 0x2729:
    case 0x2762:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.spr";
#endif
        SetAnim(4, 7, 0);
        break;
    case 0x272A:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbd\xc3\xc1\xee" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mabp_sizz1.spr";
#endif
        SetAnim(4, 7, 0);
        break;
    case 10000:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 0xC, 2);
        break;
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2763:
        if (Rand(2)) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_1.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_1.spr";
#else
            m_resName = "juyeon\\snripozz\\sizz1_1.act";
            m_sprName = "juyeon\\snripozz\\sizz1_1.spr";
#endif
        } else {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbd\xc3\xc1\xee" "1_2.spr";
#else
            m_resName = "juyeon\\snripozz\\sizz1_2.act";
            m_sprName = "juyeon\\snripozz\\sizz1_2.spr";
#endif
        }
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the attack, and the spell: the cast animation (0x2727 /
// 0x2728) ends with the element flash, the release (0x2729 / 0x272A)
// casts the spell two ticks after its animation ends.
int CBattleSizz::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2762:
        if (m_doneTicks == 2)
            ChangeState(10000);
        break;
    case 0x2727:
    case 0x2728:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            g_gameFrame->Message(this, 10, 100, 0, 0);
            switch (g_magicTable.GetMagicTypeInfo(m_skillId)->element) {
            case 1:
                SpawnEffect(0xF1);
                g_gameFrame->Message(NULL, 0xC, 0xF1, 0, 0);
                break;
            case 2:
                SpawnEffect(0xD2);
                g_gameFrame->Message(NULL, 0xC, 0xD2, 0, 0);
                break;
            case 3:
                SpawnEffect(0xE3);
                g_gameFrame->Message(NULL, 0xC, 0xE3, 0, 0);
                break;
            case 4:
                SpawnEffect(0x102);
                g_gameFrame->Message(NULL, 0xC, 0x102, 0, 0);
                break;
            }
            if (m_state == 0x2727)
                ChangeState(0x2729);
            else
                ChangeState(0x272A);
        }
        break;
    case 0x2729:
    case 0x272A:
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_doneTicks == 2) {
            g_session.CastMagic(m_slot, m_isParty);
            ChangeState(10000);
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a spell command (9) starts the cast 0x2727.
void CBattleSizz::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 9) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2727);
            m_1F8 = 0;
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleMaria2 (Act 2 Maria)
// ---------------------------------------------------------------------

// "플래쉬_애로우" (Flash Arrow): fired from range, no run-up.
#define FLASH_ARROW "\xc7\xc3\xb7\xa1\xbd\xac_\xbe\xd6\xb7\xce\xbf\xec"

IMPLEMENT_FACTORY_NAMED(CBattleMaria2, "battlemaria2")

CBattleMaria2::CBattleMaria2()
{
    m_menuId = 1;
}

CBattleMaria2::~CBattleMaria2()
{
}

// Slot 15: each skill has a run-up and a strike; the point cast 0x2729
// and the leap 0x2754 (airborne) use the gray steel sprite.
void CBattleMaria2::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    switch (state) {
    case 10000:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 0xC, 2);
        break;
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2759:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\snbk_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\snbk_mariah2.spr";
#endif
        SetAnim(0, 8, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\snbk_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\snbk_mariah2.spr";
#endif
        SetAnim(4, 1, 0);
        break;
    case 0x275A:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\brrabk_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\brrabk_mariah2.spr";
#endif
        SetAnim(0, 8, 2);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\brrabk_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\brrabk_mariah2.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2753:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2729:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\gray_steel_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\gray_steel_mariah2.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xd7\xb7\xb9\xc0\xcc\xbd\xba\xc6\xbf_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\gray_steel_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\gray_steel_mariah2.spr";
#endif
        SetAnim(4, 8, 0);
        m_inAir = 1;
        m_vel.y = -2.5f;
        break;
    case 0x275D:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xbe\xe0\xc0\xfa_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xbe\xe0\xc0\xfa_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hodoju_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hodoju_mariah2.spr";
#endif
        SetAnim(0, 8, 2);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xbe\xe0\xc0\xfa_\xb8\xb6\xb8\xae\xbe\xc6" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xbe\xe0\xc0\xfa_\xb8\xb6\xb8\xae\xbe\xc6" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hodoju_mariah2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hodoju_mariah2.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 4, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "2_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "2_1.spr";
#else
        m_resName = "juyeon\\snripozz\\mariah2_1.act";
        m_sprName = "juyeon\\snripozz\\mariah2_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the skill chosen (0x2722) picks the run-up by skill id; each
// run-up walks to the target (or the point) and strikes within 10 units.
int CBattleMaria2::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2722:
        switch (m_skillId) {
        case 0x61:
            ChangeState(0x2759);
            break;
        case 0x62:
            ChangeState(0x275A);
            break;
        case 0x63:
            ChangeState(0x275D);
            break;
        case 0x64:
            ChangeState(0x275C);
            break;
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x84:
        case 0x88:
        case 0x89:
        case 0x8A:
        case 0x8B:
        case 0x90:
        case 0x91:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
        case 0xAF:
            ChangeState(0x275B);
            break;
        case 0x83:
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2759:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick > 30)
            SetAfterimage(0, 10, 0x88FFFFFF);
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 20)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x275A:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick > 60)
            SetAfterimage(0, 10, 0x88FFFFFF);
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 50)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x275B:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW)
                ChangeState(0x2753);
            else if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2753);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW && m_tick < 45)
                m_hitKind = 1;
            else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW && m_tick > 45)
                m_hitKind = 2;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW)
                ChangeState(10000);
            else
                ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_destX, m_destZ) < 10.0f)
                ChangeState(0x2729);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2729:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_tick <= 1) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (m_target)
            FaceTo(m_destX, m_destZ);
        if (m_animDone)
            ChangeState(0x2754);
        break;
    case 0x2754:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_destX, m_destZ);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x275D:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2755);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2755:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 50)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 60)
            SetAfterimage(0, 10, 0x88FFFFFF);
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleMaria2::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleMaria
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleMaria, "battlemaria")

CBattleMaria::CBattleMaria()
{
    m_menuId = 1;
}

CBattleMaria::~CBattleMaria()
{
}

// Slot 15: the hammer skill (id 0: aim 0x2765, charge 0x2766, blow
// 0x2767) and the two sword run-ups use their own sprites; the victory
// pose is one of two at random.
void CBattleMaria::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 10000:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 0xC, 2);
        break;
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2765:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\mariamokk-hkburigi.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mariamokk-hkburigi.spr";
#endif
        SetAnim(0, 8, 2);
        break;
    case 0x2766:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 3, 2);
        m_walkTo.Set(m_pos.x, 0.0f, m_pos.z);
        break;
    case 0x2767:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\maria\xb8\xf1\xb0\xcb-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\mariamokk-hkburigi.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mariamokk-hkburigi.spr";
#endif
        SetAnim(4, 0x14, 0);
        break;
    case 0x2759:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\snbk_mariah1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\snbk_mariah1.spr";
#endif
        SetAnim(0, 8, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc2\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\snbk_mariah1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\snbk_mariah1.spr";
#endif
        SetAnim(4, 1, 0);
        break;
    case 0x275A:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\brrabk_mariah1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\brrabk_mariah1.spr";
#endif
        SetAnim(0, 8, 2);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc7\xfc\xb6\xf3\xb9\xda_\xb8\xb6\xb8\xae\xbe\xc6" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\brrabk_mariah1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\brrabk_mariah1.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2753:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 4, 0);
        break;
    case 0x2763:
        if (Rand(2)) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_1.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_1.spr";
#else
            m_resName = "juyeon\\snripozz\\mariah1_1.act";
            m_sprName = "juyeon\\snripozz\\mariah1_1.spr";
#endif
        } else {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xb8\xb6\xb8\xae\xbe\xc6" "1_2.spr";
#else
            m_resName = "juyeon\\snripozz\\mariah1_2.act";
            m_sprName = "juyeon\\snripozz\\mariah1_2.spr";
#endif
        }
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: as Maria2's, with the hammer skill instead of the point cast
// and the fourth run-up. The hammer charge gives up (gauge back to 50)
// when blocked for 55 frames or after 600.
int CBattleMaria::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2722:
        switch (m_skillId) {
        case 0:
            ChangeState(0x2765);
            break;
        case 0x61:
            ChangeState(0x2759);
            break;
        case 0x62:
            ChangeState(0x275A);
            break;
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x84:
        case 0x88:
        case 0x89:
        case 0x8A:
        case 0x8B:
        case 0x90:
        case 0x91:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
        case 0xAF:
            ChangeState(0x275B);
            break;
        case 0x83:
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2765:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick > 50)
            ChangeState(0x2766);
        break;
    case 0x2766:
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 10 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        if (m_stuckTicks > 55 || m_tick > 600) {
            m_gauge = 50.0f;
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 34.0f)
                ChangeState(0x2767);
        }
        break;
    case 0x2767:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (m_tick == 2)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb8\xb6\xb8\xae\xbe\xc6" "1-\xc8\xeb\xbb\xd1\xb8\xae\xb1\xe2.wav");
#else
            PlayWave("mariah1-hkburigi.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick == 20)
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2759:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick > 30)
            SetAfterimage(0, 10, 0x88FFFFFF);
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 20)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x275A:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick > 60)
            SetAfterimage(0, 10, 0x88FFFFFF);
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 50)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x275B:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        SetAfterimage(1, 50, 0x88FFFFFF);
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW)
                ChangeState(0x2753);
            else if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2753);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW && m_tick < 45)
                m_hitKind = 1;
            else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW && m_tick > 45)
                m_hitKind = 2;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW)
                ChangeState(10000);
            else
                ChangeState(0x2713);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleMaria::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleElluard2 (Act 2 Elluard)
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleElluard2, "battleelluard2")

CBattleElluard2::CBattleElluard2()
{
    m_menuId = 2;
}

CBattleElluard2::~CBattleElluard2()
{
}

// Slot 15: Elluard's states with the _elluard2 sprites and one victory
// pose.
void CBattleElluard2::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 10000:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 0xC, 2);
        break;
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2759:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2\xb9\xf6\xbd\xba\xc6\xae_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2\xb9\xf6\xbd\xba\xc6\xae_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\oksipitlbesstu__elluard2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\oksipitlbesstu__elluard2.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard2.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard2.spr";
#endif
        SetAnim(4, 8, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2753:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc6\xc4\xc0\xcc\xbe\xee\xb7\xb2\xbd\xba\xc5\xe8_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc6\xc4\xc0\xcc\xbe\xee\xb7\xb2\xbd\xba\xc5\xe8_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\sspaiieerlsstm__elluard2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\sspaiieerlsstm__elluard2.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x275D:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc6\xf7\xc8\xb9_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc6\xf7\xc8\xb9_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\pohk__elluard2.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\pohk__elluard2.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "2_1.spr";
#else
        m_resName = "juyeon\\snripozz\\_elluard2_1.act";
        m_sprName = "juyeon\\snripozz\\_elluard2_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the sword techniques. 0x2751 and 0x2754 are jumps (gravity
// 0.1 until they land); 0x2752 chains into 0x2756.
int CBattleElluard2::StateStep(int state)
{
    switch (state) {
    case 0x2712: {
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        int unused = 0;
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    }
    case 0x2722:
        switch (m_skillId) {
        case 0x65:
            ChangeState(0x2759);
            break;
        case 0x66:
            ChangeState(0x275A);
            break;
        case 0x97:
            ChangeState(0x275C);
            break;
        case 0x96:
            ChangeState(0x275D);
            break;
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x84:
        case 0x90:
        case 0x91:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
        case 0xAF:
            ChangeState(0x275B);
            break;
        case 0x83:
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2759:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 20.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            m_vel.y = -1.0f;
            m_inAir = 1;
            m_gravity = 0.1f;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 130) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        if (m_animDone) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            SetAfterimage(1, 20, 0xFF8080FF);
            ChangeState(0x2756);
        }
        break;
    case 0x2756:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            switch (m_skillId) {
            case 0x7F:
            case 0x80:
            case 0x81:
            case 0x82:
            case 0x84:
                if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 33.0f)
                    ChangeState(0x2753);
                break;
            default:
                if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                    ChangeState(0x2753);
                break;
            }
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        switch (m_skillId) {
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x84:
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
            break;
        default:
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            break;
        }
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        }
        if (Distance2d(m_destX, m_destZ) < 30.0f)
            ChangeState(0x2754);
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_gravity = 0.1f;
            FaceTo(m_destX, m_destZ);
            SetAfterimage(1, 20, 0xFF8080FF);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.1f, m_slot, m_isParty));
        if (m_tick == 65) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_tick > 180) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x275D:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2755);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2755:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleElluard2::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleElluard
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleElluard, "battleelluard")

CBattleElluard::CBattleElluard()
{
    m_menuId = 2;
}

CBattleElluard::~CBattleElluard()
{
}

// Slot 15: the sword technique sprites (_elluard1) and one of two
// victory poses at random.
void CBattleElluard::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 10000:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 0xC, 2);
        break;
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2759:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2\xb9\xf6\xbd\xba\xc6\xae_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xc1\xbd\xc3\xc7\xc7\xc6\xb2\xb9\xf6\xbd\xba\xc6\xae_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\oksipitlbesstu__elluard1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\oksipitlbesstu__elluard1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xbe\xee\xc6\xae\xbf\xfe\xc0\xcc\xba\xea_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\raiieetuwaiibu__elluard1.spr";
#endif
        SetAnim(4, 8, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2753:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc6\xc4\xc0\xcc\xbe\xee\xb7\xb2\xbd\xba\xc5\xe8_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc6\xc4\xc0\xcc\xbe\xee\xb7\xb2\xbd\xba\xc5\xe8_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\sspaiieerlsstm__elluard1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\sspaiieerlsstm__elluard1.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x275D:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 4, 2);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc6\xf7\xc8\xb9_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc6\xf7\xc8\xb9_\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\pohk__elluard1.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\pohk__elluard1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2763:
        if (Rand(2)) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_1.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_1.spr";
#else
            m_resName = "juyeon\\snripozz\\_elluard1_1.act";
            m_sprName = "juyeon\\snripozz\\_elluard1_1.spr";
#endif
        } else {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbf\xa4\xb7\xf9\xbe\xee\xb5\xe5" "1_2.spr";
#else
            m_resName = "juyeon\\snripozz\\_elluard1_2.act";
            m_sprName = "juyeon\\snripozz\\_elluard1_2.spr";
#endif
        }
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the sword techniques. 0x2751 and 0x2754 are jumps (gravity
// 0.1 until they land); 0x2752 chains into 0x2756. The run-ups play the
// footstep before the no-target check.
int CBattleElluard::StateStep(int state)
{
    switch (state) {
    case 0x2712: {
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        int unused = 0;
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    }
    case 0x2722:
        switch (m_skillId) {
        case 0x65:
            ChangeState(0x2759);
            break;
        case 0x66:
            ChangeState(0x275A);
            break;
        case 0x97:
            ChangeState(0x275C);
            break;
        case 0x96:
            ChangeState(0x275D);
            break;
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x84:
        case 0x90:
        case 0x91:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
        case 0xAF:
            ChangeState(0x275B);
            break;
        case 0x83:
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2759:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 20.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            m_vel.y = -1.0f;
            m_inAir = 1;
            m_gravity = 0.1f;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 130) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        if (m_animDone) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            SetAfterimage(1, 20, 0xFF8080FF);
            ChangeState(0x2756);
        }
        break;
    case 0x2756:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            switch (m_skillId) {
            case 0x7F:
            case 0x80:
            case 0x81:
            case 0x82:
            case 0x84:
                if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 33.0f)
                    ChangeState(0x2753);
                break;
            default:
                if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                    ChangeState(0x2753);
                break;
            }
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        switch (m_skillId) {
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x84:
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
            break;
        default:
            if (m_target)
                FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            break;
        }
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        }
        if (Distance2d(m_destX, m_destZ) < 30.0f)
            ChangeState(0x2754);
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_gravity = 0.1f;
            FaceTo(m_destX, m_destZ);
            SetAfterimage(1, 20, 0xFF8080FF);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.1f, m_slot, m_isParty));
        if (m_tick == 65) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_tick > 180) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x275D:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2755);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2755:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleElluard::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleAi
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleAi, "battleai")

CBattleAi::CBattleAi()
{
    m_menuId = 8;
    m_1F8 = 0;
}

CBattleAi::~CBattleAi()
{
}

// Slot 15: the three weapon specials (gugkfu, spkuch, spyngn), the
// spell sprite and the victory pose; 0x2755 is a leap.
void CBattleAi::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2729:
    case 0x2762:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xc1\xd8\xba\xf1.wav");
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbe\xc6\xc0\xcc.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd_\xbe\xc6\xc0\xcc.spr";
#else
        PlayWave("mabpredy.wav");
        m_resName = "juyeon\\jutu\\spsumovn\\mabp_aaii.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mabp_aaii.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2759:
    case 0x275A:
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xcd\xb0\xee\xc7\xb3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xcd\xb0\xee\xc7\xb3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\gugkfu.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\gugkfu.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xcd\xb0\xee\xc7\xb3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb1\xcd\xb0\xee\xc7\xb3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\gugkfu.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\gugkfu.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xa2\xb1\xc3\xc3\xe0.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xa2\xb1\xc3\xc3\xe0.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\spkuch.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\spkuch.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2753:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xa2\xbf\xac\xb0\xe6.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xa2\xbf\xac\xb0\xe6.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\spyngn.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\spyngn.spr";
#endif
        SetAnim(0, 2, 0);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xa2\xbf\xac\xb0\xe6.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xa2\xbf\xac\xb0\xe6.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\spyngn.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\spyngn.spr";
#endif
        SetAnim(4, 4, 0);
        m_inAir = 1;
        m_vel.y = -2.5f;
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbe\xc6\xc0\xcc_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbe\xc6\xc0\xcc_1.spr";
#else
        m_resName = "juyeon\\snripozz\\aaii_1.act";
        m_sprName = "juyeon\\snripozz\\aaii_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the plain attack hits harder late in its swing with a knuckle
// (12) or the holy-fire order (13); the full-gauge attack picks one of
// three specials by the weapon's name.
int CBattleAi::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            switch (g_itemTable.m_items[m_char->GetWeapon()]->Get(7)) {
            case 12:
                if (m_tick < 50)
                    m_hitKind = 1;
                else
                    m_hitKind = 2;
                break;
            case 13:
                if (m_tick < 50)
                    m_hitKind = 1;
                else
                    m_hitKind = 2;
                break;
            default:
                m_hitKind = 0;
                break;
            }
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2762:
        if (m_doneTicks == 2)
            ChangeState(10000);
        break;
    case 0x2729:
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_doneTicks == 1) {
            switch (g_magicTable.GetMagicTypeInfo(m_skillId)->element) {
            case 1:
                SpawnEffect(0xF1);
                g_gameFrame->Message(NULL, 0xC, 0xF1, 0, 0);
                break;
            case 2:
                SpawnEffect(0xD2);
                g_gameFrame->Message(NULL, 0xC, 0xD2, 0, 0);
                break;
            case 3:
                SpawnEffect(0xE3);
                g_gameFrame->Message(NULL, 0xC, 0xE3, 0, 0);
                break;
            case 4:
                SpawnEffect(0x102);
                g_gameFrame->Message(NULL, 0xC, 0x102, 0, 0);
                break;
            }
            g_gameFrame->Message(this, 10, 100, 0, 0);
        }
        if (m_doneTicks == 2) {
            g_session.CastMagic(m_slot, m_isParty);
            ChangeState(10000);
        }
        break;
    case 0x2722:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            if (g_itemTable.GetItem(m_char->GetWeapon())->m_key == "\xb9\xd9\xb1\xd7\xb3\xab")          // 바그낙
                ChangeState(0x2759);
            else if (g_itemTable.GetItem(m_char->GetWeapon())->m_key == "\xc4\xab\xc0\xcc\xc0\xfa\xb3\xca\xc5\xac")  // 카이저너클
                ChangeState(0x275A);
            else if (g_itemTable.GetItem(m_char->GetWeapon())->m_key == "\xbc\xba\xc8\xad\xb7\xc9")     // 성화령
                ChangeState(0x275B);
            else
                ChangeState(0x2712);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2759:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        }
        if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 2.0f)
            ChangeState(0x2751);
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
#if defined(ARC_FAMILY_2001)
        // The 2001 family does not translate.
        ShowCaption("\xb1\xcd\xb0\xee\xc7\xb3(\xd0\xa1\xcd\xd6\xf9\xa6)");   // 귀곡풍(鬼哭風)
#else
        ShowCaption(Translate("\xb1\xcd\xb0\xee\xc7\xb3(\xd0\xa1\xcd\xd6\xf9\xa6)"));   // 귀곡풍(鬼哭風)
#endif
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        if (m_animDone)
            ChangeState(0x2754);
        break;
    case 0x2754:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.Swing(m_slot, m_isParty, 100.0f);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        }
        if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 2.0f)
            ChangeState(0x2752);
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (m_tick <= 1) {
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            ShowCaption("\xc3\xa2\xb1\xc3\xc3\xe0(\xf3\xe6\xcf\xe1\xf5\xed)");   // 창궁축(槍弓蹴)
#else
            ShowCaption(Translate("\xc3\xa2\xb1\xc3\xc3\xe0(\xf3\xe6\xcf\xe1\xf5\xed)"));   // 창궁축(槍弓蹴)
#endif
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 50)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.Swing(m_slot, m_isParty, 100.0f);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
        }
        if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 5.0f)
            ChangeState(0x2753);
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate.
            ShowCaption("\xc3\xa2\xbf\xac\xb0\xe6(\xf3\xe6\xe6\xe6\xcc\xcd)");   // 창연경(槍連勁)
#else
            ShowCaption(Translate("\xc3\xa2\xbf\xac\xb0\xe6(\xf3\xe6\xe6\xe6\xcc\xcd)"));   // 창연경(槍連勁)
#endif
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone)
            ChangeState(0x2755);
        break;
    case 0x2755:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 60)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.Swing(m_slot, m_isParty, 1.0f);
        }
        if (m_animDone)
            ChangeState(0x2713);
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a spell command (9) casts at once (0x2729); a full-gauge
// attack empties the gauge and goes to the weapon special (0x2722).
void CBattleAi::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 9)
            ChangeState(0x2729);
        else if (command == 0 && c == 1) {
            m_char->m_gauge = 0;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleTenzi
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleTenzi, "battletenzi")

CBattleTenzi::CBattleTenzi()
{
    m_menuId = 3;
}

CBattleTenzi::~CBattleTenzi()
{
}

// Slot 15: three of the swings have one sprite per weapon type (7, 8
// and 9); any other type shows a debug error box. The victory pose is
// picked the same way.
void CBattleTenzi::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 4, 0);
        break;
    case 0x2759:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2751:
        if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 7) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb5\xb5\xb8\xb3\xc3\xe0_\xc3\xa2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb5\xb5\xb8\xb3\xc3\xe0_\xc3\xa2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\dolipc_sp.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\dolipc_sp.spr";
#endif
            m_inAir = 1;
            m_vel.y = -2.7f;
            SetAnim(0, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 8) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb5\xb5\xb8\xb3\xc3\xe0_\xba\xc0.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb5\xb5\xb8\xb3\xc3\xe0_\xba\xc0.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\dolipc__b.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\dolipc__b.spr";
#endif
            m_inAir = 1;
            m_vel.y = -2.7f;
            SetAnim(0, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 9) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb5\xb5\xb8\xb3\xc3\xe0_\xc6\xfa\xbe\xcf.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb5\xb5\xb8\xb3\xc3\xe0_\xc6\xfa\xbe\xcf.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\dolipc_fall.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\dolipc_fall.spr";
#endif
            m_inAir = 1;
            m_vel.y = -2.7f;
            SetAnim(0, 4, 0);
        } else
            ShowError("Hey.!! Hey.. Hey.. dont' use skill!! of TENZI");
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2752:
        if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 7) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc3\xa2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc3\xa2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\yukeik_sp.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\yukeik_sp.spr";
#endif
            SetAnim(0, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 8) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xba\xc0.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xba\xc0.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\yukeik__b.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\yukeik__b.spr";
#endif
            SetAnim(0, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 9) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc6\xfa\xbe\xcf.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc6\xfa\xbe\xcf.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\yukeik_fall.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\yukeik_fall.spr";
#endif
            SetAnim(0, 4, 0);
        } else
            ShowError("Hey.!! Hey.. Hey.. dont' use skill!! of TENZI");
        break;
    case 0x2755:
        if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 7) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc3\xa2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc3\xa2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\yukeik_sp.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\yukeik_sp.spr";
#endif
            SetAnim(4, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 8) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xba\xc0.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xba\xc0.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\yukeik__b.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\yukeik__b.spr";
#endif
            SetAnim(4, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 9) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc6\xfa\xbe\xcf.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc0\xaf\xb0\xe8\xc0\xcd_\xc6\xfa\xbe\xcf.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\yukeik_fall.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\yukeik_fall.spr";
#endif
            SetAnim(4, 4, 0);
        } else
            ShowError("Hey.!! Hey.. Hey.. dont' use skill!! of TENZI");
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2753:
        if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 7) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xaa\xc7\xb3\xc3\xe0_\xc3\xa2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xaa\xc7\xb3\xc3\xe0_\xc3\xa2.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\ykfuch_sp.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\ykfuch_sp.spr";
#endif
            SetAnim(0, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 8) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xaa\xc7\xb3\xc3\xe0_\xba\xc0.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xaa\xc7\xb3\xc3\xe0_\xba\xc0.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\ykfuch__b.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\ykfuch__b.spr";
#endif
            SetAnim(0, 4, 0);
        } else if (g_itemTable.m_items[m_char->GetWeapon()]->Get(7) == 9) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xaa\xc7\xb3\xc3\xe0_\xc6\xfa\xbe\xcf.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xaa\xc7\xb3\xc3\xe0_\xc6\xfa\xbe\xcf.spr";
#else
            m_resName = "juyeon\\jutu\\spsumovn\\ykfuch_fall.act";
            m_sprName = "juyeon\\jutu\\spsumovn\\ykfuch_fall.spr";
#endif
            SetAnim(0, 4, 0);
        } else
            ShowError("Hey.!! Hey.. Hey.. dont' use skill!! of TENZI");
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 2, 2);
        break;
    case 0x2754:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 1, 0);
        break;
    case 0x275E:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xc0\xb1\xb8\xc5\xbb\xc0\xe5.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xc0\xb1\xb8\xc5\xbb\xc0\xe5.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\ohgutlja.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\ohgutlja.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0, 4, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 4, 0);
        break;
    case 0x2766:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2767:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xba\xc0\xc5\xb8\xbd\xd6\xb0\xdf.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xba\xc0\xc5\xb8\xbd\xd6\xb0\xdf.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\_btasggn.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\_btasggn.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2727:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc2\xf7\xbf\xc3\xb8\xae\xb1\xe2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc2\xf7\xbf\xc3\xb8\xae\xb1\xe2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\caolrigi.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\caolrigi.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2729:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc2\xf7\xbf\xc3\xb8\xae\xb1\xe2.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc2\xf7\xbf\xc3\xb8\xae\xb1\xe2.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\caolrigi.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\caolrigi.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x2763:
        if (g_itemTable.GetItem(m_char->GetWeapon())->Get(7) == 7) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc3\xa2.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc3\xa2.spr";
#else
            m_resName = "juyeon\\snripozz\\tenz_sp.act";
            m_sprName = "juyeon\\snripozz\\tenz_sp.spr";
#endif
        } else if (g_itemTable.GetItem(m_char->GetWeapon())->Get(7) == 8) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xba\xc0.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xba\xc0.spr";
#else
            m_resName = "juyeon\\snripozz\\tenz__b.act";
            m_sprName = "juyeon\\snripozz\\tenz__b.spr";
#endif
        } else {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc7\xef\xb9\xf6\xb5\xe5.act";
            m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xd9\xc1\xf6_\xc7\xef\xb9\xf6\xb5\xe5.spr";
#else
            m_resName = "juyeon\\snripozz\\tenz__hbede.act";
            m_sprName = "juyeon\\snripozz\\tenz__hbede.spr";
#endif
        }
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: the run-ups walk to their distance and start the swing; the
// swings set +0x170 to 3 and cast the selected skill on the attack
// frames. 0x2753 is a slow jump (gravity 0.5); 0x2754 casts every fifth
// tick as well when the skill is 브류낙.
int CBattleTenzi::StateStep(int state)
{
    switch (state) {
    case 0x2712: {
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        int unused = 0;
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    }
    case 0x2722:
        switch (m_skillId) {
        case 0x67:
            ChangeState(0x2759);
            break;
        case 0x68:
            ChangeState(0x275A);
            break;
        case 0x69:
            ChangeState(0x275B);
            break;
        case 0x9B:
            ChangeState(0x275E);
            break;
        case 0x9C:
            ChangeState(0x2766);
            break;
        case 0x99:
            ChangeState(0x2727);
            break;
        case 0x98:
        case 0x9A:
        case 0x9D:
        case 0xA0:
        case 0xAF:
            ChangeState(0x275C);
            break;
        case 0x9E:
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0x9F:
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2759:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (m_target->Distance2d(m_pos.x, m_pos.z) < 20.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        }
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 60) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(0x2755);
        break;
    case 0x2755:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 30.0f)
                ChangeState(0x2753);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            m_vel.y = -1.5f;
            m_inAir = 1;
            m_gravity = 0.5f;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.3f, m_slot, m_isParty));
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 40.0f && g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xba\xea\xb7\xf9\xb3\xab")
                ChangeState(0x2754);
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2754);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_tick % 5 == 0 && g_skillTable.GetSkillTypeInfo(m_skillId)->name == "\xba\xea\xb7\xf9\xb3\xab")
            g_session.CastSkill(m_slot, m_isParty);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275E:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2756);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2756:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            g_session.CastSkill(m_slot, m_isParty);
            ChangeState(10000);
        }
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            g_session.CastSkill(m_slot, m_isParty);
            ChangeState(10000);
        }
        break;
    case 0x2766:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2767);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2767:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
            // Empty test (likely a compiled-out debug line): emits no
            // code but moves the /Od register turn one step, as in the
            // original.
            if (m_tick)
                ;
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 25)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2727:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 50, 0, 0);
            ChangeState(0x2729);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2729:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            if (m_tick < 30)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleTenzi::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleCeline
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCeline, "battleceline")

CBattleCeline::CBattleCeline()
{
    m_menuId = 4;
}

CBattleCeline::~CBattleCeline()
{
}

// Slot 15: 0x2751 is a jump; the victory pose is cell_1.
void CBattleCeline::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbe\xd6\xb7\xce\xbf\xec\xbb\xfe\xbf\xf6.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbe\xd6\xb7\xce\xbf\xec\xbb\xfe\xbf\xf6.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\eerouhshwa.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\eerouhshwa.spr";
#endif
        m_inAir = 1;
        m_vel.y = -3.5f;
        SetAnim(0, 4, 0);
        break;
    case 0x2752:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2753:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\boroguda.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\boroguda.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xc6\xae\xb4\xd7\xbe\xd6\xb7\xce.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xc6\xae\xb4\xd7\xbe\xd6\xb7\xce.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\raeettningro.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\raeettningro.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd\xc5\xba.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb8\xb6\xb9\xfd\xc5\xba.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\mabptn.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\mabptn.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2766:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 3, 2);
        break;
    case 0x2767:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 4, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbc\xbf\xb8\xb0_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xbc\xbf\xb8\xb0_1.spr";
#else
        m_resName = "juyeon\\snripozz\\cell_1.act";
        m_sprName = "juyeon\\snripozz\\cell_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: Celine's skills are cast from where she stands, apart from the
// run-ups 0x275C and 0x2766, which walk to the walk target and go up into
// the slow lift 0x2754.
int CBattleCeline::StateStep(int state)
{
    CBattleActor* enemy;

    switch (state) {
    case 10000:
        m_target = g_session.NearestEnemy(m_slot, m_isParty);
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        break;
    case 0x2723:
        enemy = g_session.NearestEnemy(m_slot, m_isParty);
        if (enemy) {
            m_target = enemy;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        }
        if (m_gauge == 100.0f)
            ChangeState(10000);
        break;
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.ShootBullet(m_slot, m_isParty);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2722:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        switch (m_skillId) {
        case 0xA1:
            ChangeState(0x2751);
            break;
        case 0xA2:
            ChangeState(0x2752);
            break;
        case 0xA3:
            ChangeState(0x275B);
            break;
        case 0xA4:
            ChangeState(0x275C);
            break;
        case 0xA5:
            ChangeState(0x2755);
            break;
        case 0x6A:
        case 0x6B:
        case 0x6C:
            ChangeState(0x2756);
            break;
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        case 0xAF:
            ChangeState(0x2766);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2751:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2752:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x275B:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(0x2753);
        break;
    case 0x2753:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_destX, m_destZ) < 20.0f)
                ChangeState(0x2754);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            m_vel.y = -2.3f;
            m_inAir = 1;
            m_gravity = 0.2f;
            FaceTo(m_destX, m_destZ);
            SetAfterimage(1, 20, 0xFF8080FF);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 120) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x2755:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2756:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            g_session.CastSkill(m_slot, m_isParty);
            ChangeState(10000);
        }
        break;
    case 0x2757:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2758:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2766:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "2.wav");
#else
            PlayWave("darigi2.wav");
#endif
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            // BUG-BATTLE-043: Celine's dash 0x2766 enters 0x2754 instead of her finisher 0x2767.
            if (Distance2d(m_destX, m_destZ) < 10.0f)
                ChangeState(0x2767);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2767:
        if (m_tick <= 1) {
            FaceTo(m_destX, m_destZ);
            SetAfterimage(1, 20, 0xFF8080FF);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.2f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 120) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleCeline::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleCarrot
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleCarrot, "battlecarrot")

CBattleCarrot::CBattleCarrot()
{
    m_menuId = 5;
}

CBattleCarrot::~CBattleCarrot()
{
}

// Slot 15: 0x2751 hmchgi_crot, 0x2752 raiijidr, 0x2753/0x2756 ssflriaame;
// the victory pose is crot_1.
void CBattleCarrot::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2759:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xc9\xc4\xa1\xb1\xe2_\xc4\xb3\xb7\xb5.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xc9\xc4\xa1\xb1\xe2_\xc4\xb3\xb7\xb5.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hmchgi_crot.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hmchgi_crot.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xc2\xa1\xb9\xae.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb6\xf3\xc0\xcc\xc2\xa1\xb9\xae.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\raiijidr.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\raiijidr.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2753:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc7\xc3\xb8\xb4\xbe\xc6\xb8\xd3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc7\xc3\xb8\xb4\xbe\xc6\xb8\xd3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\ssflriaame.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\ssflriaame.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc7\xc3\xb8\xb4\xbe\xc6\xb8\xd3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xba\xc7\xc3\xb8\xb4\xbe\xc6\xb8\xd3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\ssflriaame.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\ssflriaame.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2754:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275D:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2755:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc4\xb3\xb7\xb5_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc4\xb3\xb7\xb5_1.spr";
#else
        m_resName = "juyeon\\snripozz\\crot_1.act";
        m_sprName = "juyeon\\snripozz\\crot_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: every skill starts with a dash to the target (0x2759-0x275D)
// and then plays its swing state.
int CBattleCarrot::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2722:
        switch (m_skillId) {
        case 0x7C:
            ChangeState(0x2759);
            break;
        case 0x7D:
            ChangeState(0x275A);
            break;
        case 0x7E:
            ChangeState(0x275B);
            break;
        case 0x86:
        case 0x87:
            ChangeState(0x275C);
            break;
        case 0x74:
        case 0x75:
        case 0x76:
        case 0x77:
        case 0x78:
        case 0x79:
        case 0x7A:
        case 0x7B:
        case 0xAF:
            ChangeState(0x275D);
            break;
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2759:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone) {
            g_session.CastSkill(m_slot, m_isParty);
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 30.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            m_vel.y = -1.0f;
            m_inAir = 1;
            m_gravity = 0.2f;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 60) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2753);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (m_animDone)
            ChangeState(0x2756);
        break;
    case 0x2756:
        if (m_tick <= 1) {
            m_vel.y = -2.0f;
            m_inAir = 1;
            m_gravity = 1.5f;
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2754);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275D:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2755);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2755:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleCarrot::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattlePeach
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattlePeach, "battlepeach")

CBattlePeach::CBattlePeach()
{
    m_menuId = 6;
}

CBattlePeach::~CBattlePeach()
{
}

// Slot 15: 0x2753 hmchgi_pich, 0x2755/0x2756 bkflresh; the victory pose
// is pich_1.
void CBattlePeach::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2751:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2752:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2753:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xc9\xc4\xa1\xb1\xe2_\xc7\xc7\xc4\xa1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xc9\xc4\xa1\xb1\xe2_\xc7\xc7\xc4\xa1.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hmchgi_pich.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hmchgi_pich.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2754:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275D:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\bkflresh.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\bkflresh.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xb9\xe9\xc7\xc3\xb7\xa1\xbc\xc5.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\bkflresh.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\bkflresh.spr";
#endif
        SetAnim(4, 2, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc7\xc7\xc4\xa1_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc7\xc7\xc4\xa1_1.spr";
#else
        m_resName = "juyeon\\snripozz\\pich_1.act";
        m_sprName = "juyeon\\snripozz\\pich_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: 0x2751 and the casts 0x2757/0x2758 stay in place; the other
// skills dash to the target first (0x275A-0x275D).
int CBattlePeach::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2722:
        switch (m_skillId) {
        case 0x6F:
            ChangeState(0x275D);
            break;
        case 0x70:
        case 0x71:
        case 0x72:
        case 0x73:
            ChangeState(0x2751);
            break;
        case 0x74:
        case 0x75:
        case 0x76:
        case 0x77:
        case 0x78:
        case 0x79:
        case 0x7A:
        case 0x7B:
        case 0xAF:
            ChangeState(0x275A);
            break;
        case 0x7C:
            ChangeState(0x275B);
            break;
        case 0x86:
        case 0x87:
            ChangeState(0x275C);
            break;
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2751:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2752);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 20, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2753);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 20, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2754);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 20, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275D:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "1.wav");
#else
            PlayWave("darigi1.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 5.0f)
                ChangeState(0x2755);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2755:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 20, 0x88FFFFFF);
            ChangeState(0x2756);
        }
        break;
    case 0x2756:
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.1f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            if (m_tick < 40)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 20, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone)
            ChangeState(10000);
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattlePeach::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CBattleKreutzer
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CBattleKreutzer, "battlekreutzer")

CBattleKreutzer::CBattleKreutzer()
{
    m_menuId = 7;
}

CBattleKreutzer::~CBattleKreutzer()
{
}

// Slot 15: 0x2751 ynhasl, 0x2729/0x2752 snrk_b, 0x2754 husauh,
// 0x275D/0x272A/0x2728/0x2755 hren, 0x2756 chsnrk; the victory pose is
// kuroizeruu_1.
void CBattleKreutzer::ChangeState(int state)
{
    SetAfterimage(0, 10, 0x88FFFFFF);
    m_hitKind = 0;
    switch (state) {
    case 0x2712:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2759:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2751:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xac\xc8\xad\xbc\xb3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbf\xac\xc8\xad\xbc\xb3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\ynhasl.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\ynhasl.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x275A:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2729:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc5\xb6\xf4\xba\xc0.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc5\xb6\xf4\xba\xc0.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\snrk_b.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\snrk_b.spr";
#endif
        SetAnim(0, 0x10, 0);
        break;
    case 0x2752:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc5\xb6\xf4\xba\xc0.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xbd\xc5\xb6\xf4\xba\xc0.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\snrk_b.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\snrk_b.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x275B:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2753:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x275C:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2754:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xdf\xbb\xe7\xbf\xec.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xdf\xbb\xe7\xbf\xec.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\husauh.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\husauh.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    case 0x275D:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hren.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hren.spr";
#endif
        SetAnim(4, 8, 2);
        break;
    case 0x272A:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hren.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hren.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2728:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hren.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hren.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x2755:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc8\xab\xb7\xc3.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\hren.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\hren.spr";
#endif
        SetAnim(4, 4, 0);
        break;
    case 0x275E:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2756:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xb5\xbd\xc5\xb6\xf4.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xc0\xfc\xc5\xf5\\\xc6\xaf\xbc\xf6\xb5\xbf\xc0\xdb\\\xc3\xb5\xbd\xc5\xb6\xf4.spr";
#else
        m_resName = "juyeon\\jutu\\spsumovn\\chsnrk.act";
        m_sprName = "juyeon\\jutu\\spsumovn\\chsnrk.spr";
#endif
        SetAnim(0, 4, 0);
        break;
    case 0x2757:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2758:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(0x1C, 8, 0);
        break;
    case 0x2766:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(4, 8, 2);
        break;
    case 0x2767:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        SetAnim(8, 8, 0);
        break;
    case 0x2763:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_resName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3_1.act";
        m_sprName = "\xc1\xd6\xbf\xac\xb1\xde\\\xbd\xc2\xb8\xae\xc6\xf7\xc1\xee\\\xc5\xa9\xb7\xce\xc0\xcc\xc3\xbc\xb8\xa3_1.spr";
#else
        m_resName = "juyeon\\snripozz\\kuroizeruu_1.act";
        m_sprName = "juyeon\\snripozz\\kuroizeruu_1.spr";
#endif
        SetAnim(0, 8, 0);
        break;
    default:
        m_resName = m_char->m_battleActName;
        m_sprName = m_char->m_battleSprName;
        CBattlePlayer::ChangeState(state);
        return;
    }
    SetState(state);
}

// Slot 7: every skill dashes in first; 0x275A and 0x275E aim at the
// stored point m_destX/m_destZ.
int CBattleKreutzer::StateStep(int state)
{
    switch (state) {
    case 0x2712:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.Swing(m_slot, m_isParty, 1.0f);
        if (m_animDone) {
            if (m_attackKind == 0)
                ChangeState(0x2713);
            else if (m_attackKind == 1)
                ChangeState(10000);
            else
                ChangeState(0x2723);
        }
        break;
    case 0x2722:
        switch (m_skillId) {
        case 0x6D:
            ChangeState(0x2759);
            break;
        case 0x6E:
            ChangeState(0x275A);
            break;
        case 0x8C:
            ChangeState(0x275C);
            break;
        case 0x8E:
            ChangeState(0x275D);
            break;
        case 0x8F:
            ChangeState(0x275E);
            break;
        case 0x7F:
        case 0x80:
        case 0x81:
        case 0x82:
        case 0x83:
        case 0x84:
        case 0x88:
        case 0x89:
        case 0x8A:
        case 0x8B:
        case 0x90:
        case 0x91:
        case 0x92:
        case 0x93:
        case 0x94:
        case 0x95:
        case 0xAF:
            ChangeState(0x275B);
            break;
        case 0x8D:
            ChangeState(0x2766);
            break;
        case 0xA9:
        case 0xAA:
        case 0xAB:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB4:
        case 0xB5:
            ChangeState(0x2757);
            break;
        case 0xAC:
        case 0xAD:
        case 0xAE:
        case 0xB6:
        case 0xB7:
            ChangeState(0x2758);
            break;
        default:
            ChangeState(0x2711);
            break;
        }
        break;
    case 0x2759:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2751);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2751:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 50)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275A:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_destX, m_destZ) < 10.0f)
                ChangeState(0x2729);
        }
        if (m_tick > 300)
            ChangeState(0x2729);
        break;
    case 0x2729:
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_destX, m_destZ);
        if (m_animDone)
            ChangeState(0x2752);
        break;
    case 0x2752:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_destX, m_destZ);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    case 0x275B:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW)
                ChangeState(0x2753);
            else if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2753);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2753:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW && m_tick < 45)
                m_hitKind = 1;
            else if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW && m_tick > 45)
                m_hitKind = 2;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            if (g_skillTable.GetSkillTypeInfo(m_skillId)->name == FLASH_ARROW)
                ChangeState(10000);
            else
                ChangeState(0x2713);
        }
        break;
    case 0x275C:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x2754);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2754:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame()) {
            if (m_tick < 50)
                m_hitKind = 1;
            else
                m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(0x2713);
        }
        break;
    case 0x275D:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 10.0f)
                ChangeState(0x272A);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x272A:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (PollAttackFrame()) {
            m_hitKind = 1;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
            if (m_tick > 70)
                ChangeState(0x2755);
        }
        break;
    case 0x2728:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
        }
        Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (m_tick > 20)
            ChangeState(0x2755);
        break;
    case 0x2755:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            Walk(g_session.ScaleSpeed(0.4f, m_slot, m_isParty));
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_tick > 60) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    case 0x275E:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (m_tick % 20 == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb4\xde\xb8\xae\xb1\xe2" "3.wav");
#else
            PlayWave("darigi3.wav");
#endif
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_destX, m_destZ);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_destX, m_destZ) < 10.0f)
                ChangeState(0x2756);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2756:
        if (m_tick <= 1) {
            m_vel.y = -3.0f;
            m_inAir = 1;
            m_gravity = 0.7f;
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_destX, m_destZ);
        if (PollAttackFrame()) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
        }
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            m_gravity = 1.0f;
            m_inAir = 0;
            m_vel.y = 0.0f;
            ChangeState(10000);
        }
        break;
    case 0x2757:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        m_hitImmuneTicks = 3;
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    case 0x2758:
        if (m_tick <= 1) {
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
        if (PollAttackFrame())
            g_session.CastSkill(m_slot, m_isParty);
        if (m_animDone) {
            SetAfterimage(0, 10, 0x88FFFFFF);
            ChangeState(10000);
        }
        break;
    case 0x2766:
        if (m_tick <= 1)
            SetAfterimage(1, 20, 0x88FFFFFF);
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            Walk(g_session.ScaleSpeed(0.7f, m_slot, m_isParty));
            if (Distance2d(m_target->m_pos.x, m_target->m_pos.z) < 30.0f)
                ChangeState(0x2767);
        }
        if (m_tick > 300)
            ChangeState(10000);
        break;
    case 0x2767:
        if (m_tick <= 1) {
            FaceTo(m_target->m_pos.x, m_target->m_pos.z);
            SetAfterimage(1, 20, 0xFF8080FF);
            SpawnEffect(0x3F3);
            g_gameFrame->Message(this, 10, 30, 0, 0);
        }
        m_hitImmuneTicks = 3;
        if (!m_target) {
            ChangeState(10000);
            break;
        }
        if (m_target)
            Walk(g_session.ScaleSpeed(0.5f, m_slot, m_isParty));
        if (m_animDone) {
            m_hitKind = 2;
            g_session.CastSkill(m_slot, m_isParty);
            ChangeState(10000);
        }
        break;
    default:
        return CBattlePlayer::StateStep(state);
    }
    return 1;
}

// Slot 5: a skill command (10) starts the skill choice 0x2722.
void CBattleKreutzer::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CBattleActor* from = (CBattleActor*)sender;

    switch (msg) {
    case 0x2727: {
        if (a)
            m_target = (CBattleActor*)a;
        m_gauge = 0.0f;
        m_tick = 0;
        int command = b;
        if (command == 10) {
            m_hitImmuneTicks = 60;
            ChangeState(0x2722);
        } else
            CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
    default:
        CBattlePlayer::Message(sender, msg, a, b, c);
        break;
    }
}
