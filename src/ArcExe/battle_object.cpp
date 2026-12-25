// battle_object.cpp - the shared battle base: CBattleObject (every
// fighter and every effect on the battlefield), CBattleActor (a
// fighter), the after-image CBattleIllusion, the pop-up battle word
// CBattleMsg and its damage digit CBattleNumber.

#include "Common.h"
#include "platform/dialogue_history.h"
#include "BattleActor.h"
#include "Effect2d.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "Attr.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "Math3d.h"
#include "RC.h"
#include "App.h"
#include <math.h>

// The depth of the pop-up words (CBattleMsg::Draw), just in front of
// the near end of the depth range.
const float WORD_DEPTH = 0.1f;          // 0063BBB8

CBattleObject::CBattleObject()
{
    m_tint = 0xFFFFFFFF;
    m_frameTick = 0;
    m_endRule = 0;
    m_savedState = 10000;
    m_savedTick = 0;
    m_animDone = 0;
    m_doneTicks = 0;
    m_hitStop = 0;
    m_scaleX = 1.0f;
    m_scaleY = 1.0f;
    m_shakeTimer = 0;
    m_shakeSide = 0;
    m_attackWait = 0;
    m_backwards = 0;
    m_ownerSlot = -1;
    m_hitRadius = 0;
}

CBattleObject::~CBattleObject()
{
}

float CBattleObject::Distance2d(float x, float z)
{
    float dz;
    float d;
    float dx;

    dx = x - m_pos.x;
    dz = z - m_pos.z;
    d = (float)sqrt(dx * dx + dz * dz);
#if defined(ARC_FAMILY_2001)
    // The 2001 family: the subtraction is its own statement
    // (fsub, then fcom without the extra fld st(0) of the folded form).
    d -= m_hitRadius;
    return d >= 0.0f ? d : 0.0f;
#else
    return (d -= m_hitRadius) >= 0.0f ? d : 0.0f;
#endif
}

float CBattleObject::Distance3d(float x, float y, float z)
{
    float dz;
    float flat;
    float d;
    float dx;
    float dy;

    dx = x - m_pos.x;
    dz = z - m_pos.z;
    dy = y - m_pos.y;
    flat = (float)sqrt(dx * dx + dz * dz);
    d = (float)sqrt(dy * dy + flat * flat);
#if defined(ARC_FAMILY_2001)
    // The 2001 family: the subtraction is its own statement
    // (fsub, then fcom without the extra fld st(0) of the folded form).
    d -= m_hitRadius;
    return d >= 0.0f ? d : 0.0f;
#else
    return (d -= m_hitRadius) >= 0.0f ? d : 0.0f;
#endif
}

void CBattleObject::AddTint(int a, int r, int g, int b)
{
    int rAlpha = m_tint >> 24 & 0xFF;
    int rRed = m_tint >> 16 & 0xFF;
    int rGreen = m_tint >> 8 & 0xFF;
    int rBlue = m_tint & 0xFF;

    rAlpha += a;
    rRed += r;
    rGreen += g;
    rBlue += b;
    if (rAlpha < 0) rAlpha = 0;
    if (rRed < 0) rRed = 0;
    if (rGreen < 0) rGreen = 0;
    if (rBlue < 0) rBlue = 0;
    if (rAlpha > 0xFF) rAlpha = 0xFF;
    if (rRed > 0xFF) rRed = 0xFF;
    if (rGreen > 0xFF) rGreen = 0xFF;
    if (rBlue > 0xFF) rBlue = 0xFF;
    m_tint = (rAlpha << 24) + (rRed << 16) + (rGreen << 8) + rBlue;
}

void CBattleObject::SetAnim(int action, int ticksPerFrame, int endRule)
{
    m_baseAction = action;
    m_action = action;
    m_frame = 0;
    m_frameTick = 0;
    m_ticksPerFrame = ticksPerFrame;
    m_endRule = endRule;
    m_animDone = 0;
    m_doneTicks = 0;
    m_attackWait = 0;
}

void CBattleObject::AdvanceFrame()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());

    m_tick++;
    if (m_animDone) {
        m_doneTicks++;
        return;
    }
    m_frameTick++;
    if (m_frameTick == m_ticksPerFrame) {
        m_frameTick = 0;
        if (!m_backwards)
            m_frame++;
        else
            m_frame--;
        if (m_frame >= act->GetFrameCount(m_action) || m_frame < 0) {
            switch (m_endRule) {
            case 0:
                m_frame = act->GetFrameCount(m_action) - 1;
                m_animDone = 1;
                break;
            case 2:
                m_frame = 0;
                break;
            case 3:
                if (!m_backwards) {
                    m_frame = act->GetFrameCount(m_action) - 1;
                    m_backwards = 1;
                } else {
                    m_frame = 0;
                    m_backwards = 0;
                }
                break;
            }
        }
    }
}

void CBattleObject::ChangeState(int state)
{
    SetState(state);
}

void CBattleObject::Fall(float gravity)
{
    CVector oldPos = m_pos;
    C3dContext* context = (C3dContext*)g_gameFrame->GetContext();
    float ground;

    m_groundY = context->GetGroundHeight(&m_pos);
    if (m_inAir) {
        m_pos.y += m_vel.y;
        m_vel.y += 0.2f * gravity;
        if (m_vel.y < 0.0f) {
        } else if (context->IsSolid(m_pos)) {
            m_inAir = 0;
            SpawnEffect(0x3F1);
            m_pos.y = m_groundY;
        }
    } else {
        ground = context->GetGroundHeight(&m_pos);
        if (ground - 3.0f < m_pos.y) {
            m_pos.y = ground;
        } else {
            m_inAir = 1;
            m_vel.y = 0.2f * gravity;
        }
    }
}

void CBattleObject::Slot10()
{
}

void CBattleObject::Animate()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir;

    if (m_state == 0x2732 || m_state == 0x2733 || m_state == 0x2734) {
        switch (m_state) {
        case 0x2732:
            m_frame = m_tick / m_ticksPerFrame;
            if (m_frame >= act->GetFrameCount(m_action) - 1)
                m_frame = act->GetFrameCount(m_action) - 1;
            break;
        case 0x2733:
            m_frame = m_tick / m_ticksPerFrame % act->GetFrameCount(m_action);
            break;
        }
    } else {
        dir = PickDirection(m_rot.y);
        AdvanceFrame();
        m_action = m_baseAction + dir;
        if (m_action >= act->GetActionCount())
            m_action = act->GetActionCount() - 1;
        if (m_frame >= act->GetFrameCount(m_action))
            m_frame = act->GetFrameCount(m_action) - 1;
        if (m_frame < 0)
            m_frame = 0;
        PlayFootstep(m_prevAction, m_prevFrame);
        m_prevAction = m_baseAction;
        m_prevFrame = m_frame;
    }
}

void CBattleObject::Integrate()
{
    m_pos.x += m_vel.x;
    m_pos.y += m_vel.y;
    m_pos.z += m_vel.z;
}

void CBattleObject::ShowCaption(const char* text)
{
    g_gameFrame->Message(this, 3, (intptr_t)text, 0, 0);
}

int CBattleObject::ShowDamage(int damage, int kind, float dx, float dy, float dz, int col, int row)
{
    DWORD colour = 0xFFFFFFFF;
    int count = 0;
    int numbers[3];
    int i;
    CBattleNumber* num;
    CArcturusContext* scene;

    if (damage >= 999) {
        count = 3;
        numbers[0] = 9;
        numbers[1] = 9;
        numbers[2] = 9;
    } else if (damage >= 100) {
        count = 3;
        numbers[0] = damage / 100;
        numbers[1] = (damage - numbers[0] * 100) / 10;
        numbers[2] = damage - numbers[0] * 100 - numbers[1] * 10;
    } else if (damage >= 10) {
        count = 2;
        numbers[0] = damage / 10;
        numbers[1] = damage - numbers[0] * 10;
    } else if (damage >= 0) {
        count = 1;
        numbers[0] = damage;
    }
    if (kind == 0) {
        colour = 0xFFFFFFFF;
    } else if (kind == 1) {
        colour = 0xFFFF0000;
        kind = 0;
    }
    if (kind == 2)
        kind = 1;
    for (i = 0; i < count; i++) {
        num = new CBattleNumber;
        num->m_col = i + col;
        num->m_row = row;
        num->m_pos = m_pos;
        num->m_pos.x += dx;
        num->m_pos.y += dy - 9.0f;
        num->m_pos.z += dz;
        num->m_vel.y = 0;
        num->m_inAir = 1;
        num->m_sprName = "system/battletext.spr";
        num->m_resName = "system/battletext.act";
        num->m_action = kind;
        num->m_frame = numbers[i];
        num->m_frameTick = 0;
        num->m_tint = colour;
        num->m_animDone = 1;
        num->m_owner = this;
        scene = (CArcturusContext*)g_gameFrame->GetContext();
        scene->m_battle.push_back(num);
    }
    return 0;
}

CBattleMsg* CBattleObject::ShowWord(int id, float dx, float dy, float dz)
{
    CArcturusContext* world;
    CBattleMsg* msg = new CBattleMsg;

    msg->m_pos = m_pos;
    msg->m_pos.x += dx;
    msg->m_pos.y += dy - 12.0f;
    msg->m_pos.z += dz;
    // The scatter takes whole degrees as radians (no DegToRad); the
    // update pins the word to its owner anyway.
    msg->m_vel.x = sin(Rand(360)) * 0.5;
    msg->m_vel.z = cos(Rand(360)) * -0.5;
    msg->m_vel.y = -0.5f;
    msg->m_inAir = 1;
    msg->m_sprName = "system/battletext.spr";
    msg->m_resName = "system/battletext.act";
    msg->m_owner = this;
    msg->SetAnim(id, 0, 0);
    world = (CArcturusContext*)g_gameFrame->GetContext();
    world->m_battle.push_back(msg);
    return msg;
}

void CBattleObject::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0x2E:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    case 0x33:
        SpawnEffect(a);
        break;
    }
}

void CBattleObject::Preload()
{
    GetResMgr()->Get(m_resName.c_str());
    GetResMgr()->Get(m_sprName.c_str());
}

void CBattleObject::DrawSprite(CRC* rc, CMatrix* view)
{
    CSprRes* sprm;
    float invs;
#if defined(ARC_FAMILY_2001)
    // The 2001 family: the screen point is a 24-byte object.
    // CFlatVertex (RC.h, the vertex of CFlatTri, 0x48 = 3 x 24 in the original) is the
    // existing type of that size; only sx and sy are written.
    CFlatVertex scr0;
#else
    CScreenVertex scr0;      // only the first two floats are written; the name only places it in the /Od frame
#endif
    float kx;
    int blink;
    CActRes* act;
    float headInv;

    act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    sprm = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    CVector feetv;
    CVector head;
    CActFrame* framen;
    int it;

    feetv.Transform(m_pos, *view);
    head.Transform(m_pos - CVector(0, 10.0f, 0), *view);
    if (feetv.z < CLIP_NEAR + 2.0f)
        feetv.z = CLIP_NEAR + 2.0f;
    if (head.z < CLIP_NEAR + 2.0f)
        head.z = CLIP_NEAR + 2.0f;
    invs = 1.0f / (feetv.z - 2.0f);
    headInv = 1.0f / (head.z - 2.0f);
    scr0.sx = feetv.x * invs * rc->m_projScaleX + rc->m_centerX;
    scr0.sy = feetv.y * invs * rc->m_proj08 + rc->m_centerY;
    kx = invs * rc->m_projScaleX / 7.0f;

    if (m_action >= act->GetActionCount()) {
        ShowError("Error : CBattleActor::Render - Illegal action");
        ShowError((std::string("name : ") + m_name).c_str());
        Trace(m_action);
        return;
    }
    if (m_frame >= act->GetFrameCount(m_action)) {
        ShowError("Error : CBattleActor::Render - Illegal motion");
        ShowError((std::string("name : ") + m_name).c_str());
        Trace(m_frame);
        return;
    }
    framen = act->GetFrame(m_action, m_frame);

    // While blocking the sprite jitters one pixel left and right.
    blink = 0;
    if (m_shakeTimer) {
        blink = m_shakeSide ? 1 : -1;
        if (m_tick % 2 == 0)
            m_shakeSide = 1 - m_shakeSide;
    }

    for (it = 0; it < framen->m_layerCount; it++) {
        float fa;
        float left;
        CActLayer* layer;
        DWORD tg;
        float tfr2;
        float tfb2;
        float tops;
        float tfav;
        DWORD lg;
        DWORD tr;
        DWORD tb;
        DWORD ta;
        float right;
        float fg;
        float bottoms;
        DWORD lr2;
        DWORD lb2;
        DWORD lav;
        float tfg2;
        DWORD colourx;
        float fr;
        float fb;
        layer = framen->m_layers[it];
        lav = layer->a;
        lr2 = layer->r;
        lg = layer->g;
        lb2 = layer->b;
        ta = (m_tint & 0xFF000000) >> 24;
        tr = (m_tint & 0xFF0000) >> 16;
        tg = (m_tint & 0xFF00) >> 8;
        tb = m_tint & 0xFF;
        fa = lav / 255.0f;
        fr = lr2 / 255.0f;
        fg = lg / 255.0f;
        fb = lb2 / 255.0f;
        tfav = ta / 255.0f;
        tfr2 = tr / 255.0f;
        tfg2 = tg / 255.0f;
        tfb2 = tb / 255.0f;

        fa *= tfav;
        fr *= tfr2;
        fg *= tfg2;
        fb *= tfb2;
        colourx = ((int)(fa * 255.0f) << 24) + ((int)(fr * 255.0f) << 16)
               + ((int)(fg * 255.0f) << 8) + (int)(fb * 255.0f);

        if (layer->type == 0) {
            tops = (double)scr0.sy + layer->y * kx * layer->scale * m_scaleY;
            bottoms = (double)scr0.sy + (layer->y + sprm->m_frames[layer->index]->m_height) * kx * layer->scale * m_scaleY + 1.0;
            if (layer->flags & 1) {
                left = (double)scr0.sx + (layer->x + sprm->m_frames[layer->index]->m_width) * kx * layer->scale * m_scaleX;
                right = (double)scr0.sx + layer->x * kx * layer->scale * m_scaleX + 1.0;
                if (tops >= rc->m_height || bottoms <= 0.0f || right >= rc->m_width || left <= 0.0f) {
                    if (framen->m_layerCount == 1)
                        return;
                    continue;
                }
            } else {
                left = (double)scr0.sx + layer->x * kx * layer->scale * m_scaleX;
                right = (double)scr0.sx + (layer->x + sprm->m_frames[layer->index]->m_width) * kx * layer->scale * m_scaleX + 1.0;
                if (tops >= rc->m_height || bottoms <= 0.0f || left >= rc->m_width || right <= 0.0f) {
                    if (framen->m_layerCount == 1)
                        return;
                    continue;
                }
            }
            if ((colourx & 0xFF000000) == 0xFF000000 || m_68) {
                CDepthSprite d;
                d.top = tops;
                d.bottom = bottoms;
                d.left = blink + left;
                d.right = blink + right;
                d.rhw = it * 0.00001f + invs;
                d.rhwHead = it * 0.00001f + headInv;
                d.frame = sprm->m_frames[layer->index];
                d.colour = colourx;
                d.tinted = m_68;
                d.rotation = layer->rotation;
                rc->QueueDepthSprite(d);
            } else {
                CSpritePiece p;
                p.top = tops;
                p.bottom = bottoms;
                p.left = blink + left;
                p.right = blink + right;
                p.rhw = it * 0.00001f + invs;
                p.rhwHead = it * 0.00001f + headInv;
                p.frame = sprm->m_frames[layer->index];
                p.colour = colourx;
                p.rotation = layer->rotation;
                rc->QueueSprite(p);
            }
        } else {
            // BUG-BATTLE-009: mirrored RGBA sprite layers ignore the battle actor's width scale.
            tops = (double)scr0.sy + layer->y * kx * layer->scale * m_scaleY;
            bottoms = (double)scr0.sy + (layer->y + sprm->m_rgbaFrames[layer->index]->m_height) * kx * layer->scale * m_scaleY + 1.0;
            if (layer->flags & 1) {
                left = (double)scr0.sx + layer->x * kx * layer->scale * m_scaleX;
                right = (double)scr0.sx + (layer->x + sprm->m_rgbaFrames[layer->index]->m_width) * kx * layer->scale * m_scaleX + 1.0;
                if (tops >= rc->m_height || bottoms <= 0.0f || left >= rc->m_width || right <= 0.0f) {
                    if (framen->m_layerCount == 1)
                        return;
                    continue;
                }
            } else {
                left = (double)scr0.sx + (layer->x + sprm->m_rgbaFrames[layer->index]->m_width) * kx * layer->scale * m_scaleX;
                right = (double)scr0.sx + layer->x * kx * layer->scale * m_scaleX + 1.0;
                if (tops >= rc->m_height || bottoms <= 0.0f || right >= rc->m_width || left <= 0.0f) {
                    if (framen->m_layerCount == 1)
                        return;
                    continue;
                }
            }
            CRgbaPiece q;
            q.top = tops;
            q.bottom = bottoms;
            q.left = left;
            q.right = right;
            q.rhw = it * 0.00001f + invs;
            q.rhwHead = it * 0.00001f + headInv;
            q.frame = sprm->m_rgbaFrames[layer->index];
            q.colour = colourx;
            q.rotation = layer->rotation;
            rc->QueueRgbaSprite(q);
        }
    }
    m_screenX = (int)scr0.sx;
    m_screenY = (int)scr0.sy;
}

void CBattleObject::DrawShadow(CRC* rc, CMatrix* view, float scale)
{
    if (m_94) {
        float fa;
        float invs;
        CActLayer* layer;
        CVector feetv;
        DWORD tg;
        float tfr2;
        float tfbs;
        float x1m;
        float tfas;
        CVector ground = m_pos;
        CActRes* actn;
        DWORD lgt;
        DWORD tr;
        DWORD tb;
        CScreenVertex spos;      // only the first two floats are written; the name only places it in the /Od frame
        float kv;
        DWORD ta;
        CSprRes* sprv;
        float fgs;
        float y1v;
        float x0;
        float y0x;
        DWORD lrs;
        DWORD lbt;
        DWORD lav;
        float tfg2;
        int colourx;
        float fr;
        float fb;

        ground.y = m_groundY - 0.05f;
        feetv.Transform(ground, *view);
        if (feetv.z < CLIP_NEAR + 2.0f)
            feetv.z = CLIP_NEAR + 2.0f;
        invs = 1.0f / (feetv.z - 2.0f);
        spos.sx = feetv.x * invs * rc->m_projScaleX + rc->m_centerX;
        spos.sy = feetv.y * invs * rc->m_proj08 + rc->m_centerY;
        kv = invs * rc->m_projScaleX / 7.0f;

        sprv = (CSprRes*)GetResMgr()->Get("shadow.spr");
        actn = (CActRes*)GetResMgr()->Get("shadow.act");
        layer = actn->GetFrame(0, 0)->m_layers[0];
        lav = layer->a;
        lrs = layer->r;
        lgt = layer->g;
        lbt = layer->b;
        ta = (m_tint & 0xFF000000) >> 24;
        tr = (m_tint & 0xFF0000) >> 16;
        tg = (m_tint & 0xFF00) >> 8;
        tb = m_tint & 0xFF;
        fa = lav / 255.0f;
        fr = lrs / 255.0f;
        fgs = lgt / 255.0f;
        fb = lbt / 255.0f;
        tfas = ta / 255.0f;
        tfr2 = tr / 255.0f;
        tfg2 = tg / 255.0f;
        tfbs = tb / 255.0f;
        fa *= tfas;
        fr *= tfr2;
        fgs *= tfg2;
        fb *= tfbs;
        colourx = ((int)(fa * 255.0f) << 24) + ((int)(fr * 255.0f) << 16)
               + ((int)(fgs * 255.0f) << 8) + (int)(fb * 255.0f);

        x0 = layer->x * kv * scale;
        x1m = (layer->x + sprv->m_frames[0]->m_width) * kv * scale;
        y1v = (layer->y + sprv->m_frames[0]->m_height) * kv * scale;
        y0x = layer->y * kv * scale;
        if (spos.sy + y0x >= rc->m_height || spos.sy + y1v <= 0.0f || spos.sx - x1m >= rc->m_width || spos.sx - x0 <= 0.0f)
            return;

        CShadowPiece pn;
        pn.top = spos.sy + y0x;
        pn.bottom = spos.sy + y1v;
        pn.left = spos.sx - x0;
        pn.right = spos.sx - x1m;
        pn.rhwBottom = invs;
        pn.rhwTop = invs;
        pn.frame = sprv->m_frames[0];
        pn.colour = colourx;
        rc->QueueShadow(pn);
    }
}

int CBattleActor::Stub44C(int, int, int, int, int, int, int, int)
{
    return 0;
}

int CBattleActor::Stub45B(int, int, int, int, int, int, int, int)
{
    return 0;
}

int CBattleActor::Stub46A(int, int, int, int, int, int, int, int)
{
    return 0;
}

CBattleActor::CBattleActor()
{
    m_gauge = Rand(50);
    m_battleOn = 1;
    m_hitImmuneTicks = 0;
    m_174 = 0;
    m_walkTo.Set(0, 0, 0);
    m_knockSpeed = 0;
    m_stuckTicks = 0;
    m_turns = 0;
    m_190 = 0;
    m_slot = 0;
    m_walkTarget = NULL;
    m_skillId = -1;
    m_isParty = -1;
    m_target = 0;
    m_inHitReaction = 0;
    m_attackWait = 0;
    m_1B0 = 0;
    m_1B4 = 0;
    m_hasIllusion = 0;
    m_1BC = 0;
    m_reflectMagic = 0;
    m_blockMagic = 0;
    m_illusion = 0;
    m_hitKind = 0;
    m_gravity = 1.0f;
    // BUG-BATTLE-045: initialise obstacle-skirting state.
    m_skirtDir = 0;
    m_skirtTicks = 0;
    m_clearTicks = 0;
}

CBattleActor::~CBattleActor()
{
}

bool CBattleActor::IsOutOfAction()
{
    if (m_state == 0x2750 || m_state == 0x272B || m_state == 0x2760 || m_state == 0x274E)
        return true;
    return false;
}

void CBattleActor::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;
    DrawSprite(rc, view);
    DrawShadow(rc, view, 1.0f);
}

void CBattleActor::DrawPickBox(CRC* rc, CMatrix* view)
{
    CActLayer* layer;
    int y1m;
    int x1m;
    int y0;
    int x0n;
    CSprRes* sprx;
    int left2;
    float inv;
    CVector feetn;
    int topx;
    CActFrame* frame2;
    int ix;
    CScreenVertex screen;      // only the first two floats are written; the name only places it in the /Od frame
    float kn;
    int rights;
    int bottom0;
    CActRes* actt;

    actt = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    sprx = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());

    feetn.Transform(m_pos, *view);
    if (feetn.z < CLIP_NEAR + 2.0f)
        feetn.z = CLIP_NEAR + 2.0f;
    inv = 1.0f / (feetn.z - 2.0f);
    screen.sx = feetn.x * inv * rc->m_projScaleX + rc->m_centerX;
    screen.sy = feetn.y * inv * rc->m_proj08 + rc->m_centerY;
    kn = inv * rc->m_projScaleX / 7.0f;

    if (m_action >= actt->GetActionCount()) {
        ShowError("Error : CBattleActor::Render - Illegal action");    // sic: original string says Render
        ShowError((std::string("name : ") + m_name).c_str());
        Trace(m_action);
        return;
    }
    if (m_frame >= actt->GetFrameCount(m_action)) {
        ShowError("Error : CBattleActor::Render - Illegal motion");    // sic
        ShowError((std::string("name : ") + m_name).c_str());
        Trace(m_frame);
        return;
    }
    frame2 = actt->GetFrame(m_action, m_frame);

    topx = rc->m_height;
    bottom0 = 0;
    left2 = rc->m_width;
    rights = 0;
    for (ix = 0; ix < frame2->m_layerCount; ix++) {
        layer = frame2->m_layers[ix];
        if (layer->type == 0) {
            y0 = (int)((double)screen.sy + layer->y * kn * layer->scale * m_scaleY);
            topx = y0 < topx ? y0 : topx;
            y1m = (int)((double)screen.sy + (layer->y + sprx->m_frames[layer->index]->m_height) * kn * layer->scale * m_scaleY + 1.0);
            bottom0 = y1m > bottom0 ? y1m : bottom0;
            if (layer->flags & 1) {
                x1m = (int)((double)screen.sx + (layer->x + sprx->m_frames[layer->index]->m_width) * kn * layer->scale * m_scaleX);
                rights = x1m > rights ? x1m : rights;
                x0n = (int)((double)screen.sx + layer->x * kn * layer->scale * m_scaleX + 1.0);
                left2 = x0n < left2 ? x0n : left2;
            } else {
                x0n = (int)((double)screen.sx + layer->x * kn * layer->scale * m_scaleX);
                left2 = x0n < left2 ? x0n : left2;
                x1m = (int)((double)screen.sx + (layer->x + sprx->m_frames[layer->index]->m_width) * kn * layer->scale * m_scaleX + 1.0);
                rights = x1m > rights ? x1m : rights;
            }
        } else {
            y0 = (int)((double)screen.sy + layer->y * kn * layer->scale * m_scaleY);
            topx = y0 < topx ? y0 : topx;
            y1m = (int)((double)screen.sy + (layer->y + sprx->m_rgbaFrames[layer->index]->m_height) * kn * layer->scale * m_scaleY + 1.0);
            bottom0 = y1m > bottom0 ? y1m : bottom0;
            if (layer->flags & 1) {
                x1m = (int)((double)screen.sx + (layer->x + sprx->m_rgbaFrames[layer->index]->m_width) * kn * layer->scale * m_scaleX);
                rights = x1m > rights ? x1m : rights;
                x0n = (int)((double)screen.sx + layer->x * kn * layer->scale * m_scaleX + 1.0);
                left2 = x0n < left2 ? x0n : left2;
            } else {
                x0n = (int)((double)screen.sx + layer->x * kn * layer->scale * m_scaleX);
                left2 = x0n < left2 ? x0n : left2;
                x1m = (int)((double)screen.sx + (layer->x + sprx->m_rgbaFrames[layer->index]->m_width) * kn * layer->scale * m_scaleX + 1.0);
                rights = x1m > rights ? x1m : rights;
            }
        }
    }
    g_pickList.Add(left2, rights, topx, bottom0, 5, this);
}

int CBattleActor::PollAttackFrame()
{
    int ev;

    if (m_attackWait)
        m_attackWait--;
    if (m_attackWait)
        return 0;
    ev = GetAttackEvent();
    if (ev && !m_attackWait) {
        m_attackWait = m_ticksPerFrame;
        m_hitKind = ev - 1;
        return ev;
    }
    return 0;
}

void CBattleActor::Slot10()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir;

    if (m_68 > 0)
        m_68--;
    dir = PickDirection(m_rot.y);
    m_action = m_baseAction + dir;
    if (m_frame >= act->GetFrameCount(m_action))
        m_frame = act->GetFrameCount(m_action) - 1;
}

void CBattleActor::Integrate()
{
    CVector oldPos = m_pos;
    C3dContext* context = (C3dContext*)g_gameFrame->GetContext();
    float cx = GetFrame()->m_game.m_centerX;
    float cz = GetFrame()->m_game.m_centerZ;
    float half = GetFrame()->m_game.m_fieldSize / 2.0f;
    float stepLen = (float)sqrt(m_vel.x * m_vel.x + m_vel.z * m_vel.z);
    bool walking = (!m_inAir && !m_inHitReaction && m_state != 0x2731 && stepLen > 0.001f);

    m_pos.x += m_vel.x;
    m_pos.z += m_vel.z;

    CVector checkPos;
    CVector start;
    checkPos = m_pos;
    float yOff = m_inAir ? 0.5f : 1.0f;
    checkPos.y -= yOff;
    start = checkPos;
    m_bounced = 0;

    int hit = context->TestPoint(checkPos);
    if (hit == 1) {
        m_pos.y = context->m_attr->GetHeight(m_pos.x, m_pos.z);
    } else if (hit == 2 || hit == 3) {
        // BUG-BATTLE-045: resolve combined model/cell collisions across multiple passes,
        // and steer around obstacles when straight-line walking is blocked.
        int res = hit;
        for (int pass = 0; pass < 4 && (res == 2 || res == 3); pass++) {
            if (res == 2)
                context->PushOutOfModel(&checkPos);
            else
                context->SlideOutOfCell(&checkPos);
            res = context->TestPoint(checkPos);
        }

        bool pushedOk = (res == 0 || res == 1);
        if (pushedOk && res == 1) {
            float gy = context->m_attr->GetHeight(checkPos.x, checkPos.z);
            checkPos.y = gy - yOff;
            if (context->TestPoint(checkPos) != 0)
                pushedOk = false;
        }

        bool usefulProgress = false;
        if (pushedOk) {
            float pdx = checkPos.x - oldPos.x;
            float pdz = checkPos.z - oldPos.z;
            if (walking) {
                float fwd = (pdx * m_vel.x + pdz * m_vel.z) / stepLen;
                usefulProgress = (fwd > stepLen * 0.25f);
            } else {
                usefulProgress = true;
            }
        }

        bool skirted = false;
        if (walking && (!pushedOk || !usefulProgress)) {
            static const float kSkirtAngles[4] = { 0.785398f, 1.308997f, 1.658063f, 2.094395f };
            float nx = m_vel.x / stepLen;
            float nz = m_vel.z / stepLen;

            if (m_skirtDir == 0) {
                int rightScore = 0;
                int leftScore = 0;
                for (int s = 0; s < 2; s++) {
                    float ca = (float)cos(kSkirtAngles[s]);
                    float sa = (float)sin(kSkirtAngles[s]);
                    for (int d = 1; d <= 2; d++) {
                        float dist = d * 6.0f;
                        CVector rp(oldPos.x + (nx * ca - nz * sa) * dist, oldPos.y - yOff, oldPos.z + (nx * sa + nz * ca) * dist);
                        CVector lp(oldPos.x + (nx * ca + nz * sa) * dist, oldPos.y - yOff, oldPos.z + (-nx * sa + nz * ca) * dist);
                        if (context->TestPoint(rp) == 0)
                            rightScore++;
                        if (context->TestPoint(lp) == 0)
                            leftScore++;
                    }
                }
                if (rightScore > leftScore)
                    m_skirtDir = 1;
                else if (leftScore > rightScore)
                    m_skirtDir = -1;
                else
                    m_skirtDir = (m_slot & 1) ? -1 : 1;
            }

            for (int sideTry = 0; sideTry < 2 && !skirted; sideTry++) {
                int dir = (sideTry == 0) ? m_skirtDir : -m_skirtDir;
                for (int a = 0; a < 4; a++) {
                    float ang = dir * kSkirtAngles[a];
                    float ca = (float)cos(ang);
                    float sa = (float)sin(ang);
                    CVector cand(oldPos.x + (m_vel.x * ca - m_vel.z * sa), oldPos.y, oldPos.z + (m_vel.x * sa + m_vel.z * ca));
                    if (cand.x < cx - half || cand.x > cx + half || cand.z < cz - half || cand.z > cz + half)
                        continue;
                    CVector candCheck(cand.x, cand.y - yOff, cand.z);
                    int ch = context->TestPoint(candCheck);
                    if (ch == 0 || ch == 1) {
                        if (ch == 1)
                            cand.y = context->m_attr->GetHeight(cand.x, cand.z);
                        m_pos = cand;
                        m_skirtDir = dir;
                        m_skirtTicks++;
                        m_clearTicks = 0;
                        skirted = true;
                        break;
                    }
                }
            }
        }

        if (skirted) {
            if (m_skirtTicks > 180)
                m_bounced = 1;
        } else if (pushedOk) {
            m_pos.x = checkPos.x;
            m_pos.y += checkPos.y - start.y;
            m_pos.z = checkPos.z;
            m_knockSpeed = -m_knockSpeed;
            m_bounced = 1;
        } else {
            // If oldPos itself is trapped inside an obstacle, escape to the nearest clear point at this elevation.
            CVector oldCheck(oldPos.x, oldPos.y - yOff, oldPos.z);
            int oldHit = context->TestPoint(oldCheck);
            bool escaped = false;
            if (oldHit == 2 || oldHit == 3) {
                static const float kRadii[5] = { 2.0f, 4.0f, 8.0f, 12.0f, 16.0f };
                for (int r = 0; r < 5 && !escaped; r++) {
                    for (int k = 0; k < 8; k++) {
                        float ang = k * 0.785398f;
                        float ex = oldPos.x + (float)cos(ang) * kRadii[r];
                        float ez = oldPos.z + (float)sin(ang) * kRadii[r];
                        if (ex < cx - half || ex > cx + half || ez < cz - half || ez > cz + half)
                            continue;
                        if (context->m_attr->GetCellType(ex, ez) == 1)
                            continue;
                        float ey = context->GetGroundHeightNear(ex, ez, oldPos.y);
                        if ((float)fabs(ey - oldPos.y) > 10.0f)
                            continue;
                        if (context->TestPoint(CVector(ex, ey - yOff, ez)) == 0) {
                            m_pos.Set(ex, ey, ez);
                            escaped = true;
                            break;
                        }
                    }
                }
            }
            if (!escaped) {
                m_pos = oldPos;
                m_blocked = 1;
            }
            m_knockSpeed = -m_knockSpeed;
            m_bounced = 1;
        }
    } else {
        // Keep the fighter inside the square battle field.
        if (m_pos.x < cx - half || m_pos.x > cx + half || m_pos.z < cz - half || m_pos.z > cz + half) {
            if (m_pos.x < cx - half)
                m_pos.x = cx - half;
            if (m_pos.x > cx + half)
                m_pos.x = cx + half;
            if (m_pos.z < cz - half)
                m_pos.z = cz - half;
            if (m_pos.z > cz + half)
                m_pos.z = cz + half;
            m_knockSpeed = -m_knockSpeed;
            m_bounced = 1;
        } else if (walking) {
            m_clearTicks++;
            if (m_clearTicks > 8) {
                m_skirtDir = 0;
                m_skirtTicks = 0;
            }
        }
    }
    if (!walking) {
        m_skirtDir = 0;
        m_skirtTicks = 0;
        m_clearTicks = 0;
    }
    if (m_bounced)
        m_stuckTicks++;
    else
        m_stuckTicks = 0;
    if (GetFrame()->GetWorld()->m_attr->GetCellType(m_pos.x, m_pos.z) == 4) {
        if (!m_inAir) {
            m_pos.x -= m_vel.x * 3.0f / 4.0f;
            m_pos.z -= m_vel.z * 3.0f / 4.0f;
        } else {
            m_pos.x -= m_vel.x / 2.0f;
            m_pos.z -= m_vel.z / 2.0f;
        }
    }
    if (m_state != 0x2731) {
        m_vel.x = 0;
        m_vel.z = 0;
    }
}

void CBattleActor::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CArcturusActor* actor = (CArcturusActor*)sender;
    CArcturusContext* world = GetFrame()->GetWorld();

    switch (msg) {
    case 0x2725:
        ChangeState(0x2710);
        break;
    case 0x2715:
        m_hitStop = a;
        break;
    case 0x2726:
        m_hitImmuneTicks = a;
        break;
    case 0x271D:
        if (IsOutOfAction())
            break;
        m_destX = (float)a;
        m_destZ = (float)b;
        ChangeState(0x271A);
        break;
    case 0x2729:
        if (IsOutOfAction())
            break;
        m_walkTarget = (CBattleActor*)a;
        ChangeState(0x2730);
        break;
    case 0x272A:
        if (IsOutOfAction())
            break;
        m_vel.x = a / 100.0f;
        m_vel.z = b / 100.0f;
#if defined(ARC_FAMILY_2001)
        // The 2001 family multiplies by 0.01 and then by -1.0,
        // as in CArcturusActor::Message.
        m_vel.y = (c / 100.0f) * -1.0f;
#else
        m_vel.y = c / 100.0f * -1.0f;
#endif
        m_rot.y = RadToDeg((float)atan2(m_vel.x, -m_vel.z));
        m_inAir = 1;
        ChangeState(0x2731);
        break;
    case 0x272B:
        if (IsOutOfAction())
            break;
        m_pos.x = (float)a;
        m_pos.z = (float)b;
        if (c != -1) {
            m_pos.y = (float)c;
        } else {
            m_groundY = world->GetGroundHeight(&m_pos);
            m_pos.y = m_groundY;
        }
        break;
    case 0x272C:
        if (IsOutOfAction())
            break;
        if (actor)
            FaceTo(actor->m_pos.x, actor->m_pos.z);
        else
            ShowError("\xbe\xd7\xc5\xcd\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9.");    // "액터가 없습니다." ("there is no actor.")
        break;
    case 0x272D:
        m_visible = 1;
        break;
    case 0x272E:
        m_visible = 0;
        break;
    case 0x2730:
        if (IsOutOfAction())
            break;
        if (b == 1)
            ChangeState(0x2733);
        else
            ChangeState(0x2732);
        m_action = a;
        m_frame = 0;
        m_tick = 0;
        break;
    case 0x272F:
        if (IsOutOfAction())
            break;
        ChangeState(0x2734);
        m_action = a;
        m_frame = b;
        break;
    case 0x2731:
        if (IsOutOfAction())
            break;
        {
            // a names a sprite; its animation is the .act of the same name
            std::string name((const char*)a);
            m_sprName = name;
            name.replace(name.find("."), 4, ".act");
            m_resName = name;
            ChangeState(0x2734);
            m_action = b;
            m_frame = c;
        }
        break;
    case 0x2732:
        m_94 = a;
        break;
    case 0x2733:
        m_rot.y = (float)a;
        break;
    case 0x2735:
        {
            // the emotion bubble over the head (a = icon, b = lifetime)
            if (m_emotion) {
                m_emotion->Message(this, 0x1D, 0, 0, 0);
                m_emotion = 0;
            }
            CEffectSpr* emotion = new CEffectSpr;
            emotion->Reset();
            emotion->m_owner = this;
            emotion->m_12C = 0;
            if (b)
                emotion->m_lifetime = b;
            emotion->m_emotion = a;
            emotion->m_sprName = "system/emotion.spr";
            emotion->m_resName = "system/emotion.act";
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_back(emotion);
            m_emotion = emotion;
        }
        break;
    case 0x2736:
        {
            // the speech balloon (a = text, b = kind, c = lifetime)
            if (m_balloon) {
                m_balloon->Message(this, 0x1D, 0, 0, 0);
                m_balloon = 0;
            }
            CSysexCrowd* balloon = new CSysexCrowd;
            balloon->Reset();
            balloon->m_text = (const char*)a;
            noah::dialogue::rememberPlate(balloon->m_text, (int)b, 1);
            balloon->m_textX = 320;
            balloon->m_textY = 240;
            balloon->m_owner = this;
            balloon->m_kind = b;
            if (c)
                balloon->m_lifetime = c;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_back(balloon);
            g_gameFrame->m_crowds.push_back(balloon);
            m_balloon = balloon;
        }
        break;
    case 0x2738:
        m_battleOn = 1;
        break;
    case 0x2737:
        m_battleOn = 0;
        break;
    // BUG-BATTLE-033: freeze or knock-down after lethal spell damage overwrites the dying state (0x2718).
    case 0x2745:
        if (IsOutOfAction() || m_state == 0x2718)
            break;
        ChangeState(0x274B);
        break;
    case 0x2746:
        if (IsOutOfAction() || m_state == 0x2718)
            break;
        ChangeState(0x274C);
        m_gauge = 0;
        break;
    case 0x273A:
        if (m_balloon) {
            m_balloon->Message(NULL, 0x1D, 0, 0, 0);
            m_balloon = 0;
        }
        break;
    case 0x16:
        switch (a) {
        case 1:
            m_target = this;
            break;
        case 2:
            m_target = this;
            break;
        }
        break;
    default:
        CBattleObject::Message(sender, msg, a, b, c);
        break;
    }
}

CBattleIllusion::CBattleIllusion()
{
    m_hasIllusion = 1;
    m_visible = 1;
    m_owner = 0;
}

CBattleIllusion::~CBattleIllusion()
{
}

void CBattleIllusion::Init(CBattleActor* owner)
{
    if (owner->m_isParty)
        m_hp = g_session.m_chars[g_session.m_party[owner->m_slot]].m_hp;
    else
        m_hp = g_session.m_enemies[owner->m_slot].m_hp;
    m_owner = owner;
    m_isParty = owner->m_isParty;
    m_resName = owner->m_resName;
    m_sprName = owner->m_sprName;
    SetAnim(0, 6, 2);
    if (m_resName.empty() || m_sprName.empty())
        m_visible = 0;
    m_rot.y = owner->m_rot.y;
    m_pos.x = owner->m_pos.x + sin(DegToRad(Rand(360))) * (Rand(10) + 12);
    m_pos.z = owner->m_pos.z + cos(DegToRad(Rand(360))) * (Rand(10) + 12);
    m_pos.y = owner->m_pos.y;
    m_pos.y = GetWorld()->GetGroundHeight(&m_pos);
    m_groundY = m_pos.y;
    m_tint = 0xFFFFFF;
    m_visible = 1;
    m_state = 10000;
    m_tick = 0;
}

bool CBattleIllusion::Update()
{
    if (!m_visible)
        return true;
    if (m_tick < 120) {
        AddTint(2, 0, 0, 0);
    } else if (m_state == 0x272B) {
        AddTint(-2, 0, 0, 0);
        if (!(m_tint & 0xFF000000))
            m_visible = 0;
    } else {
        m_tint = 0xA1FFFFFF;
    }
    Slot10();
    m_tick++;
    return true;
}

void CBattleIllusion::Slot10()
{
    m_resName = m_owner->m_resName;
    m_sprName = m_owner->m_sprName;
    m_action = m_owner->m_action;
    m_frame = m_owner->m_frame;
    m_pos.y = GetWorld()->GetGroundHeight(&m_pos);
    m_groundY = m_pos.y;
}

void CBattleIllusion::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CActor* from = sender;

    switch (msg) {
    case 0x2712:
        if (sender)
            sender->Message(this, 0x2713, a, 0, 0);
        m_hp -= a;
        if (m_hp < 0)
            m_state = 0x272B;
        break;
    case 0x2E:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

void CBattleIllusion::Draw(CRC* rc, CMatrix* view)
{
    if (m_visible) {
        CBattleObject::DrawSprite(rc, view);
        CBattleObject::DrawShadow(rc, view, 1.0f);
    }
}

CBattleMsg::CBattleMsg()
{
    m_owner = 0;
    m_col = 0;
    m_row = 0;
}

CBattleMsg::~CBattleMsg()
{
}

void CBattleMsg::Slot10()
{
}

bool CBattleMsg::Update()
{
    if (m_owner) {
        m_pos.x = m_owner->m_pos.x;
        m_pos.y = m_owner->m_pos.y - 21.0f;
        m_pos.z = m_owner->m_pos.z;
    }
    AddTint(-2, 0, 0, 0);
    m_tick++;
    if (m_tick > 120)
        return false;
    return true;
}

void CBattleMsg::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;

    float oow;
    CVector pos;
    CScreenVertex vs;      // only the first two floats are written; the name only places it in the /Od frame
    float factor;
    CVector head;
    float headInv;
    CActRes* actRes;
    CActFrame* frm;
    int n;
    CSprRes* sprRes;

    actRes = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    sprRes = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    pos.Transform(m_pos, *view);
    head.Transform(m_pos - CVector(0, 10.0f, 0), *view);
    if (pos.z < CLIP_NEAR + 2.0f)
        pos.z = CLIP_NEAR + 2.0f;
    if (head.z < CLIP_NEAR + 2.0f)
        head.z = CLIP_NEAR + 2.0f;
    oow = 1.0f / (pos.z - 2.0f);
    headInv = 1.0f / (head.z - 2.0f);
    factor = oow * rc->m_projScaleX / 7.0f;
    // m_col / m_row step digits of a number by ten (scaled) pixels
    vs.sx = pos.x * oow * rc->m_projScaleX + rc->m_centerX + m_col * 10 * factor / 0.7f;
    vs.sy = pos.y * oow * rc->m_proj08 + rc->m_centerY + m_row * 10 * factor / 0.7f;

    if (m_action >= actRes->GetActionCount()) {
        ShowError("Error : CArcturusActor::Render - Illegal action");
        ShowError((std::string("name : ") + m_name).c_str());
        Trace(m_action);
        return;
    }
    if (m_frame >= actRes->GetFrameCount(m_action)) {
        ShowError("Error : CArcturusActor::Render - Illegal motion");
        ShowError((std::string("name : ") + m_name).c_str());
        Trace(m_frame);
        return;
    }
    frm = actRes->GetFrame(m_action, m_frame);
    for (n = 0; n < frm->m_layerCount; n++) {
        CActLayer* layer = frm->m_layers[n];
        float x0f = layer->x * factor * m_scaleX;
        float x1f = (layer->x + sprRes->m_frames[layer->index]->m_width) * factor * m_scaleX;
        float y1f = (layer->y + sprRes->m_frames[layer->index]->m_height) * factor * m_scaleY;
        float y0f = layer->y * factor * m_scaleY;

        if (vs.sy + y0f >= rc->m_height || vs.sy + y1f <= 0.0f || vs.sx - x1f >= rc->m_width || vs.sx - x0f <= 0.0f)
            continue;
        CSpritePiece p;
        p.top = vs.sy + y0f;
        p.bottom = vs.sy + y1f;
        p.left = vs.sx - (!(layer->flags & 1) ? x0f : x1f);
        p.right = vs.sx - (!(layer->flags & 1) ? x1f : x0f);
        p.rhw = WORD_DEPTH - 0.0001f;
        p.rhwHead = WORD_DEPTH - 0.0001f;
        p.frame = sprRes->m_frames[layer->index];
        p.colour = m_tint;
        p.rotation = 0;
        rc->QueueSprite(p);
    }
}

CBattleNumber::CBattleNumber()
{
}

CBattleNumber::~CBattleNumber()
{
}

bool CBattleNumber::Update()
{
    if (m_owner) {
        m_pos.x = m_owner->m_pos.x;
        m_pos.y = m_owner->m_pos.y - 15.0f - m_vel.y;
        m_pos.z = m_owner->m_pos.z;
    }
    m_vel.y += 0.12f;
    AddTint(-2, 0, 0, 0);
    if (m_tick > 120)
        return false;
    m_tick++;
    return true;
}
