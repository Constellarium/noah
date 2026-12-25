// fieldactors.cpp - the field actor classes.
//
// CArcturusActor is the base of every sprite actor of the field and the
// battle: it adds the script, the emotion icon and speech balloon, the
// afterimage trail, the effects it spawned, gravity with a gravity
// factor, and the shared message handler of the field interpreter.
// CArcturus3dActor is a map model with a script: it plays animation
// ranges on messages, runs its ::Action label when examined and adds
// itself to the pick list when drawn.

#include "Common.h"
#include "platform/dialogue_history.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "ArcturusActor.h"
#include "RC.h"
#include "BattleMagic.h"
#include "Arcturus3dActor.h"
#include "FieldEnemy.h"
#include "ParticleEffect.h"
#include "ParticleMaker.h"
#include "SoundSource.h"
#include "TgaTexture.h"
#include "Effect2d.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "3dView.h"
#include "Attr.h"
#include "Ground.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "Math3d.h"
#include "Wave.h"
#include "Player.h"

// 1e-5 is a bare literal here. The original keeps this copy in this file's
// compiler-generated constant run, and battle_object's DrawSprite uses the
// same copy; rsm_camera has its own.

// ---------------------------------------------------------------------
// CArcturusActor
// ---------------------------------------------------------------------

// The static registrar instance.
IMPLEMENT_FACTORY_NAMED(CArcturusActor, "arcturusactor")

// SpawnEffect formats a debug line here; nothing prints it.
// Defined after the registrar: precompiled-header .bss is in reverse
// declaration order, and the original has it just before it.
// 256 bytes: in RotP the registrar follows 0x100 after it. On the DVD
// the gap is 0x104 only because the SP5 compiler rounds the registrar
// up to 8; the DVD object is byte-identical with 256 and with 260.
char g_effectDebug[256];

CArcturusActor::CArcturusActor()
{
    m_visible = 1;
    m_68 = 0;
    m_emotion = 0;
    m_balloon = 0;
    m_94 = 1;
    m_destX = 0;
    m_destZ = 0;
    m_baseAction = 0;
    m_prevAction = 0;
    m_prevFrame = 0;
    m_is3d = 0;
    m_ticksPerFrame = 1;
    m_initLine = -1;
    m_afterimage = 0;
    m_afterLength = 20;
    m_afterColour = 0xFFFFFF;
    m_is3d = 0;
    m_speed = 0;
    m_emotion = 0;
    m_balloon = 0;
    m_idleCount = rand();
    m_children.resize(0);
    m_vel.Set(0, 0, 0);
}

// Tell every spawned effect that its owner is gone (0x273C).
CArcturusActor::~CArcturusActor()
{
    if (m_children.size()) {
        std::list<CArcturusEffect*>::iterator it = m_children.begin();
        while (it != m_children.end()) {
            (*it)->Message(this, 0x273C, 0, 0, 0);
            it++;
        }
        m_children.erase(m_children.begin(), m_children.end());
    }
}

// The sprite direction (0..3) of facing `angle` as seen by the camera.
int CArcturusActor::PickDirection(float angle)
{
    int a = (int)(((C3dView*)g_gameFrame->CFrame::GetView())->GetYaw() - angle);
    while (a < 0)
        a += 360;
    while (a >= 360)
        a -= 360;
    return a / 90;
}

// The same with eight directions (0..7).
int CArcturusActor::PickDirectionB(float angle)
{
    float a = ((C3dView*)g_gameFrame->CFrame::GetView())->GetYaw() - angle;
    int dir;
    while (a < 0.0f)
        a += 360.0f;
    while (a >= 360.0f)
        a -= 360.0f;
    if (a < 22.5 || a > 337.5)
        dir = 0;
    else
        dir = (int)((a + 22.5) / 45.0);
    return dir;
}

void CArcturusActor::FaceTo(float x, float z)
{
    float dx = x - m_pos.x;
    float dz = z - m_pos.z;
    m_rot.y = RadToDeg((float)atan2(dx, -dz));
    if (m_rot.y >= 360.0f)
        m_rot.y -= 360.0f;
    if (m_rot.y < 0.0f)
        m_rot.y += 360.0f;
}

CArcturusContext* CArcturusActor::GetWorld()
{
    return g_gameFrame->GetWorld();
}

float CArcturusActor::Distance2d(float x, float z)
{
    float dx = x - m_pos.x;
    float dz = z - m_pos.z;
    return (float)sqrt(dx * dx + dz * dz);
}

float CArcturusActor::Distance3d(float x, float y, float z)
{
    float dx = x - m_pos.x;
    float dz = z - m_pos.z;
    float dy = y - m_pos.y;
    float d = (float)sqrt(dx * dx + dz * dz);
    return (float)sqrt(dy * dy + d * d);
}

void CArcturusActor::Walk(float speed)
{
    m_vel.x = speed * sin(DegToRad(m_rot.y));
    m_vel.z = -speed * cos(DegToRad(m_rot.y));
}

CVector CArcturusActor::VectorTo(CVector p, float len)
{
    float d = Distance3d(p.x, p.y, p.z);
    float scale = len / d;
    CVector v;
    v.x = (p.x - m_pos.x) * scale;
    v.y = (p.y - m_pos.y) * scale;
    v.z = (p.z - m_pos.z) * scale;
    return v;
}

// C2dActor::Move plus deep water (cell type 4 slows the actor down), a
// square world border of +-500, and a jump (state 5) that keeps its
// horizontal speed.
void CArcturusActor::MoveWithCollision()
{
    CVector before = m_pos;
    C3dContext* c3d = (C3dContext*)g_gameFrame->GetContext();

    m_pos.x += m_vel.x;
    m_pos.z += m_vel.z;

    CVector probe;
    CVector start;
    probe = m_pos;
    if (m_inAir)
        probe.y -= 0.5f;
    else
        probe.y -= 1.0f;
    start = probe;

    switch (c3d->TestPoint(probe))
    {
    case 1:
        m_pos = before;
        m_blocked = 1;
        break;
    case 2:
        c3d->PushOutOfModel(&probe);
        if (c3d->TestPoint(probe))
        {
            m_pos = before;
            m_blocked = 1;
        }
        else
        {
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
        }
        break;
    case 3:
        c3d->SlideOutOfCell(&probe);
        if (c3d->TestPoint(probe))
        {
            m_pos = before;
            m_blocked = 1;
        }
        else
        {
            m_pos.x = probe.x;
            m_pos.y += probe.y - start.y;
            m_pos.z = probe.z;
        }
        break;
    }

    if (GetFrame()->GetWorld()->m_attr->GetCellType(m_pos.x, m_pos.z) == 4) {
        if (!m_inAir) {
            m_pos.x -= m_vel.x * 3.0f / 4.0f;
            m_pos.z -= m_vel.z * 3.0f / 4.0f;
        } else {
            m_pos.x -= m_vel.x / 2.0f;
            m_pos.z -= m_vel.z / 2.0f;
        }
    }
    if (m_pos.x < -500.0f)
        m_pos.x = -500.0f;
    if (m_pos.x > 500.0f)
        m_pos.x = 500.0f;
    if (m_pos.z < -500.0f)
        m_pos.z = -500.0f;
    if (m_pos.z > 500.0f)
        m_pos.z = 500.0f;
    if (m_state != 5) {
        m_vel.x = 0;
        m_vel.z = 0;
    }
}

// C2dActor::Fall with a gravity factor; a jump (state 5) ends in state 0.
void CArcturusActor::ApplyGravity(float gravity)
{
    CVector before = m_pos;     // copied, never used
    C3dContext* c3d = (C3dContext*)g_gameFrame->GetContext();

    m_groundY = c3d->GetGroundHeight(&m_pos);
    if (m_state == 5) {
        m_pos.y += m_vel.y;
        m_vel.y += 0.25f * gravity;
        if (m_vel.y < 0.0f) {
        } else if (m_pos.y > m_groundY) {
            m_inAir = 0;
            m_pos.y = m_groundY;
            SetState(0);
        }
    } else if (m_inAir) {
        m_pos.y += m_vel.y;
        m_vel.y += 0.25f * gravity;
        if (m_vel.y < 0.0f) {
        } else if (m_pos.y > m_groundY) {
            m_inAir = 0;
            m_pos.y = m_groundY;
        }
    } else {
        if (m_pos.y + 3.0f > m_groundY) {
            m_pos.y = m_groundY;
        } else {
            m_inAir = 1;
            m_vel.y = 0.3f * gravity;
        }
    }
}

// The messages of the field interpreter.
void CArcturusActor::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    CArcturusContext* context = GetFrame()->GetWorld();
    CArcturusActor* other = (CArcturusActor*)sender;

    switch (msg) {
    case 23:
        m_94 = a;
        break;
    case 1:
        m_visible = 1;
        break;
    case 2:
        m_visible = 0;
        break;
    case 6:
        if (other)
            FaceTo(other->m_pos.x, other->m_pos.z);
        else
            ShowError("\xba\xbc \xbe\xd7\xc5\xcd\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9.");
        break;
    case 5:
        m_rot.y = (float)a;
        break;
    case 3:
        m_pos.x = (float)a;
        m_pos.z = (float)b;
        if (c != -1) {
            m_pos.y = (float)c;
        } else {
            // BUG-FIELD-004: place on the highest surface within a jump of the terrain.
            m_groundY = context->GetPlacementHeight(&m_pos);
            m_pos.y = m_groundY;
        }
        break;
    case 11:
        if (m_initLine != -1)
            GetFrame()->RunScript(m_initLine, m_name, &m_lines);
        m_groundY = context->GetGroundHeight(&m_pos);
        break;
    case 19:
        if (b == 1)
            SetState(16);
        else
            SetState(14);
        m_action = a;
        m_frame = 0;
        m_tick = 0;
        break;
    case 21:
        {
            // the emotion icon over the head (a = icon, b = lifetime)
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
    case 51:
        SpawnEffect(a);
        break;
    case 42:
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
    case 20:
        SetState(15);
        m_action = a;
        m_frame = b;
        break;
    case 27:
        // a jump: velocity in hundredths, y upwards
        m_vel.x = a / 100.0f;
        m_vel.z = b / 100.0f;
#if defined(ARC_FAMILY_2001)
        // The 2001 family does two multiplies, by 0.01 then by -1.0;
        // /O2 keeps a parenthesised product apart.
        m_vel.y = (c / 100.0f) * -1.0f;
#else
        m_vel.y = c / 100.0f * -1.0f;
#endif
        m_rot.y = RadToDeg((float)atan2(m_vel.x, -m_vel.z));
        m_inAir = 1;
        SetState(5);
        break;
    case 25:
        {
            // a names a sprite; its animation is the .act of the same name
            std::string name((const char*)a);
            m_sprName = name;
            name.replace(name.find("."), 4, ".act");
            m_resName = name;
            SetState(15);
            m_action = b;
            m_frame = c;
        }
        break;
    case 16:
        m_ticksPerFrame = a;
        break;
    case 15:
        m_speed = a / 100.0f;
        break;
    case 26:
        m_resName = m_baseAct;
        m_sprName = m_baseSpr;
        SetState(0);
        break;
    case 4:
        m_destX = (float)a;
        m_destZ = (float)b;
        SetState(12);
        break;
    case 47:
        SetState(13);
        break;
    case 43:
        SetAfterimage(a, b ? b : m_afterLength, c ? c : m_afterColour);
        break;
    case 46:
        {
            // a spawned effect is done: forget it
            std::list<CArcturusEffect*>::iterator it = m_children.begin();
            while (it != m_children.end()) {
                if (*it == sender) {
                    m_children.erase(it);
                    break;
                }
                it++;
            }
        }
        break;
    default:
        C2dActor::Message(sender, msg, a, b, c);
        break;
    }
}

void CArcturusActor::SetAfterimage(int on, int length, int colour)
{
    if (on)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc0\xdc\xbb\xf3\xb3\xb2\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("zasamanncwri.wav");
#endif
    m_afterimage = on;
    m_afterLength = length;
    m_afterColour = colour;
}

int CArcturusActor::GetAttackEvent()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int event = act->GetFrame(m_action, m_frame)->m_event;

    if (event != -1) {
        std::string name(act->GetEventName(event));
        if (name == "attacktime.atk")
            return 1;
        if (name == "attacktime.not")
            return 2;
        if (name == "attacktime.far")
            return 3;
    }
    return 0;
}

// Play the .wav event of the current frame, once per new frame.
void CArcturusActor::PlayFootstep(int action, int frame)
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int event = act->GetFrame(m_action, m_frame)->m_event;

    if (event != -1 && (m_baseAction != action || m_frame != frame)) {
        const char* name = act->GetEventName(event);
        if (name) {
            std::string s(name);
            if (s.find(".wav") != -1)
                PlayWave(s.c_str());
        }
    }
}

CArcturusEffect* CArcturusActor::SpawnEffect(int id)
{
    sprintf(g_effectDebug, "EffectId == %d, %d\n", id, 270);
    CArcturusEffect* effect = new CArcturusEffect;
    effect->Init(this, id);
    GetWorld()->m_effects.push_back(effect);
    m_children.push_back(effect);
    return effect;
}

void CArcturusActor::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
    g_pickList.Add((int)x0, (int)x1, (int)y0, (int)y1, 2, this);
}

// CBattleObject::DrawSprite without the scale and the block jitter; the
// layers from the second one on use the head depth, every queued layer
// becomes a pick rectangle, and the shadow is drawn here too.
void CArcturusActor::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;

    CSprRes* sprx;
    float invn;
    CScreenVertex spos;      // only the first two floats are written; the name only places it in the /Od frame
    float kv;
    CActRes* act;
    float headInv;

    sprx = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    CVector feet1;
    CVector head;
    CActFrame* frame;
    int i;

    feet1.Transform(m_pos, *view);
    head.Transform(m_pos - CVector(0, 10.0f, 0), *view);
    if (feet1.z < CLIP_NEAR + 2.0f)
        feet1.z = CLIP_NEAR + 2.0f;
    if (head.z < CLIP_NEAR + 2.0f)
        head.z = CLIP_NEAR + 2.0f;
    invn = 1.0f / (feet1.z - 2.0f);
    headInv = 1.0f / (head.z - 2.0f);
    spos.sx = feet1.x * invn * rc->m_projScaleX + rc->m_centerX;
    spos.sy = feet1.y * invn * rc->m_proj08 + rc->m_centerY;
    m_screenX = (int)spos.sx;
    m_screenY = (int)spos.sy;
    kv = invn * rc->m_projScaleX / 7.0f;

    if (m_action >= act->GetActionCount()) {
        char buf[256];
        ShowError("Error : CArcturusActor::Render - Illegal action");
        sprintf(buf, "name : %s, actcnt : %d, actid : %d, ",
                m_name.c_str(), act->GetActionCount(), m_action);
        ShowError(buf);
        return;
    }
    if (m_frame >= act->GetFrameCount(m_action)) {
        char buf[256];
        ShowError("Error : CArcturusActor::Render - Illegal motion");
        ShowError((std::string("name : ") + m_name).c_str());
        sprintf(buf, "name : %s, actid : %d, motcnt : %d, motid : %d",
                m_name.c_str(), m_action, act->GetFrameCount(m_action), m_frame);
        ShowError(buf);
        return;
    }
    frame = act->GetFrame(m_action, m_frame);

    for (i = 0; i < frame->m_layerCount; i++) {
        float left;
        CActLayer* layer;
        float tops;
        DWORD lg;
        float right0;
        float bottomx;
        DWORD lr;
        DWORD lb;
        DWORD la;
        DWORD colourn;
        layer = frame->m_layers[i];
        la = layer->a;
        lr = layer->r;
        lg = layer->g;
        lb = layer->b;
        colourn = (la << 24) + (lr << 16) + (lg << 8) + lb;

        if (i == 1)
            invn = headInv;

        if (layer->type == 0) {
            tops = (double)spos.sy + layer->y * kv * layer->scale;
            bottomx = (double)spos.sy + (layer->y + sprx->m_frames[layer->index]->m_height) * kv * layer->scale + 1.0;
            if (layer->flags & 1) {
                left = (double)spos.sx + (layer->x + sprx->m_frames[layer->index]->m_width) * kv * layer->scale;
                right0 = (double)spos.sx + layer->x * kv * layer->scale + 1.0;
                if (tops >= rc->m_height || bottomx <= 0.0f || right0 >= rc->m_width || left <= 0.0f) {
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            } else {
                left = (double)spos.sx + layer->x * kv * layer->scale;
                right0 = (double)spos.sx + (layer->x + sprx->m_frames[layer->index]->m_width) * kv * layer->scale + 1.0;
                if (tops >= rc->m_height || bottomx <= 0.0f || left >= rc->m_width || right0 <= 0.0f) {
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            }
            if ((colourn & 0xFF000000) == 0xFF000000 || m_68) {
                CDepthSprite d;
                d.top = tops;
                d.bottom = bottomx;
                d.left = left;
                d.right = right0;
                d.rhw = i * 0.00001f + invn;
                d.rhwHead = i * 0.00001f + headInv;
                d.frame = sprx->m_frames[layer->index];
                d.colour = colourn;
                d.tinted = m_68;
                d.rotation = layer->rotation;
                rc->QueueDepthSprite(d);
            } else {
                CSpritePiece p;
                p.top = tops;
                p.bottom = bottomx;
                p.left = left;
                p.right = right0;
                p.rhw = i * 0.00001f + invn;
                p.rhwHead = i * 0.00001f + headInv;
                p.frame = sprx->m_frames[layer->index];
                p.colour = colourn;
                p.rotation = layer->rotation;
                rc->QueueSprite(p);
            }
        } else {
            tops = (double)spos.sy + layer->y * kv * layer->scale;
            bottomx = (double)spos.sy + (layer->y + sprx->m_rgbaFrames[layer->index]->m_height) * kv * layer->scale + 1.0;
            if (layer->flags & 1) {
                left = (double)spos.sx + layer->x * kv * layer->scale;
                right0 = (double)spos.sx + (layer->x + sprx->m_rgbaFrames[layer->index]->m_width) * kv * layer->scale + 1.0;
                if (tops >= rc->m_height || bottomx <= 0.0f || left >= rc->m_width || right0 <= 0.0f) {
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            } else {
                left = (double)spos.sx + (layer->x + sprx->m_rgbaFrames[layer->index]->m_width) * kv * layer->scale;
                right0 = (double)spos.sx + layer->x * kv * layer->scale + 1.0;
                if (tops >= rc->m_height || bottomx <= 0.0f || right0 >= rc->m_width || left <= 0.0f) {
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            }
            CRgbaPiece q;
            q.top = tops;
            q.bottom = bottomx;
            q.left = left;
            q.right = right0;
            q.rhw = i * 0.00001f + invn;
            q.rhwHead = i * 0.00001f + headInv;
            q.frame = sprx->m_rgbaFrames[layer->index];
            q.colour = colourn;
            q.rotation = layer->rotation;
            rc->QueueRgbaSprite(q);
        }
        AddPickRect(left, right0, tops, bottomx, i);
    }
    m_idleCount = 0;

    if (m_94) {
        float x01;
        CActLayer* layer;
        float y0;
        CVector ground = m_pos;
        CActRes* shadowActm;
        float x1;
        CSprRes* shadowSpr;
        float y1v;
        DWORD col;
        ground.y = m_groundY;
        feet1.Transform(ground, *view);
        if (feet1.z < CLIP_NEAR + 2.0f)
            feet1.z = CLIP_NEAR + 2.0f;
        invn = 1.0f / (feet1.z - 2.0f);
        spos.sx = feet1.x * invn * rc->m_projScaleX + rc->m_centerX;
        spos.sy = feet1.y * invn * rc->m_proj08 + rc->m_centerY;
        kv = invn * rc->m_projScaleX / 7.0f;

        shadowSpr = (CSprRes*)GetResMgr()->Get("shadow.spr");
        shadowActm = (CActRes*)GetResMgr()->Get("shadow.act");
        layer = shadowActm->GetFrame(0, 0)->m_layers[0];
        col = (layer->a << 24) + (layer->r << 16) + (layer->g << 8) + layer->b;
        y0 = (double)spos.sy + layer->y * kv;
        y1v = (double)spos.sy + (layer->y + shadowSpr->m_frames[layer->index]->m_height) * kv;
        x01 = (double)spos.sx + layer->x * kv;
        x1 = (double)spos.sx + (layer->x + shadowSpr->m_frames[layer->index]->m_width) * kv;
        if (y0 >= rc->m_height || y1v <= 0.0f || x01 >= rc->m_width || x1 <= 0.0f)
            return;

        CShadowPiece p0;
        p0.top = y0;
        p0.bottom = y1v;
        p0.left = x01;
        p0.right = x1;
        p0.rhwBottom = invn;
        p0.rhwTop = invn;
        p0.frame = shadowSpr->m_frames[0];
        p0.colour = col;
        rc->QueueShadow(p0);
    }
}

// ---------------------------------------------------------------------
// CArcturus3dActor: a map model with a script.

IMPLEMENT_FACTORY_NAMED(CArcturus3dActor, "arcturus3dactor")

CArcturus3dActor::CArcturus3dActor()
{
    m_delayPending = 0;
}

CArcturus3dActor::~CArcturus3dActor()
{
}

void CArcturus3dActor::Reset()
{
    m_animFrame = 0;
    SetState(8);
}

void CArcturus3dActor::Draw(CRC* rc, CMatrix* view)
{
    CMatrix M;
    M.Multiply(m_boxMatrix, *view);
    CScreenVertex topV[4];
    CScreenVertex bottoms[4];
    float inv;
    for (int idx = 0; idx < 4; idx++) {
        CVector a;
        CVector b;
        a.Transform(m_top[idx], M);
        b.Transform(m_bottom[idx], M);
        if (a.z < CLIP_NEAR)
            a.z = CLIP_NEAR;
        if (b.z < CLIP_NEAR)
            b.z = CLIP_NEAR;
        inv = 1.0f / a.z;
        topV[idx].sx = a.x * inv * rc->m_projScaleX + rc->m_centerX;
        topV[idx].sy = a.y * inv * rc->m_proj08 + rc->m_centerY;
        float rb = 1.0f / b.z;
        bottoms[idx].sx = b.x * rb * rc->m_projScaleX + rc->m_centerX;
        bottoms[idx].sy = b.y * rb * rc->m_proj08 + rc->m_centerY;
    }
    if (topV[0].sx <= 0 && topV[1].sx <= 0 && topV[2].sx <= 0 && topV[3].sx <= 0
        && bottoms[0].sx <= 0 && bottoms[1].sx <= 0 && bottoms[2].sx <= 0 && bottoms[3].sx <= 0)
        return;
    if (topV[0].sy <= 0 && topV[1].sy <= 0 && topV[2].sy <= 0 && topV[3].sy <= 0
        && bottoms[0].sy <= 0 && bottoms[1].sy <= 0 && bottoms[2].sy <= 0 && bottoms[3].sy <= 0)
        return;
    if (topV[0].sx >= rc->m_width && topV[1].sx >= rc->m_width
        && topV[2].sx >= rc->m_width && topV[3].sx >= rc->m_width
        && bottoms[0].sx >= rc->m_width && bottoms[1].sx >= rc->m_width
        && bottoms[2].sx >= rc->m_width && bottoms[3].sx >= rc->m_width)
        return;
    if (bottoms[0].sy >= rc->m_height && bottoms[1].sy >= rc->m_height
        && bottoms[2].sy >= rc->m_height && bottoms[3].sy >= rc->m_height
        && topV[0].sy >= rc->m_height && topV[1].sy >= rc->m_height
        && topV[2].sy >= rc->m_height && topV[3].sy >= rc->m_height)
        return;

    // A model with an ::Action line can be clicked: its screen box is
    // the span of the top corners across and from the bottom of the
    // lower corners to the top of the upper ones.
    if (m_actionLine != -1) {
        int l = min(min(topV[0].sx, topV[1].sx), min(topV[2].sx, topV[3].sx));
        int r = max(max(topV[0].sx, topV[1].sx), max(topV[2].sx, topV[3].sx));
        int t = min(min(bottoms[0].sy, bottoms[1].sy), min(bottoms[2].sy, bottoms[3].sy));
        int b = max(max(topV[0].sy, topV[1].sy), max(topV[2].sy, topV[3].sy));
        g_pickList.AddModel(l, r, t, b, 3, this);
    }

    bool mirror = false;
    if (m_scale.x < 0)
        mirror = !mirror;
    if (m_scale.y < 0)
        mirror = !mirror;
    if (m_scale.z < 0)
        mirror = !mirror;
    CMatrix W;
    W.Multiply(m_drawMatrix, *view);
    m_root->Draw(rc, W, mirror);
}

void CArcturus3dActor::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 9:
        SetState(11);
        break;
    case 10:
        SetState(10);
        break;
    case 17:
        // run line b after a frames (RSM command 0x11)
        m_delay = a;
        m_delayLine = b;
        m_delayPending = 1;
        m_timer = 0;
        break;
    case 0:
        // clicked: run ::Action unless a message or a menu is open
        if (m_actionLine != -1 && GetFrame()->m_messageState == 0
            && GetFrame()->m_choiceCount == 0) {
            g_zone = m_name;
            GetFrame()->RunScript(m_actionLine, m_name, &m_lines);
        }
        break;
    case 7:
        // open: play clip a forwards (0 = the whole animation)
        if (a == 0) {
            m_animFrom = 0;
            m_animFrame = 0;
            m_animTo = m_animLen - 160;
        } else {
            m_animFrom = (a - 1) * 160 * 10;
            m_animFrame = m_animFrom;
            m_animTo = m_animFrom + 1120;
        }
        SetState(7);
        break;
    case 8:
        // close: play clip a backwards
        if (a == 0) {
            m_animFrom = 0;
            m_animTo = m_animLen - 160;
            m_animFrame = m_animTo;
        } else {
            m_animFrom = (a - 1) * 160 * 10;
            m_animTo = m_animFrom + 1120;
            m_animFrame = m_animTo;
        }
        SetState(9);
        break;
    case 11:
        if (m_initLine != -1)
            GetFrame()->RunScript(m_initLine, m_name, &m_lines);
        break;
    case 12:
        m_storedLine = a;
        break;
    case 13:
        GetFrame()->RunScript(m_storedLine, m_name, &m_lines);
        break;
    }
}

int CArcturus3dActor::StateStep(int state)
{
    switch (state) {
    case 11:
        // play once, then rest
        m_animFrame += 80.0f * m_animSpeed;  // compound form: RotP 0x467865 (PP compiler); DVD/China code is the same either way
        if (m_animFrame >= m_animLen - 80) {
            m_animFrame = 0;
            SetState(8);
        }
        SetAnimFrame(m_animFrame);
        break;
    case 10:
        // loop
        m_animFrame += 80.0f * m_animSpeed;
        if (m_animFrame >= m_animLen - 1)
            m_animFrame = 0;
        SetAnimFrame(m_animFrame);
        break;
    case 9:
        m_animFrame -= 80.0f * m_animSpeed;
        if (m_animFrame <= m_animFrom) {
            m_animFrame = m_animFrom;
            SetState(8);
        }
        SetAnimFrame(m_animFrame);
        break;
    case 7:
        m_animFrame += 80.0f * m_animSpeed;
        if (m_animFrame >= m_animTo) {
            m_animFrame = m_animTo;
            SetState(6);
        }
        SetAnimFrame(m_animFrame);
        break;
    }
    return 1;
}

bool CArcturus3dActor::Update()
{
    if (m_delayPending && m_timer > m_delay) {
        GetFrame()->RunScript(m_delayLine, m_name, &m_lines);
        m_delayPending = 0;
    }
    m_timer++;
    if (StateStep(m_state))
        return true;
    return false;
}

// ---------------------------------------------------------------------
// CFieldEnemy: a 2D enemy on the field map. It
// wanders, chases the player when close, goes back home when it
// strays too far, and starts the battle when it touches the player.

IMPLEMENT_FACTORY_NAMED(CFieldEnemy, "enemy")

CFieldEnemy::CFieldEnemy()
{
    m_touched = 0;
}

CFieldEnemy::~CFieldEnemy()
{
}

void CFieldEnemy::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 2:     // disable
        m_visible = 0;
        m_touched = 1;
        break;
    case 1:     // enable
        m_visible = 1;
        m_touched = 0;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

int CFieldEnemy::StateStep(int state)
{
    float dist = GetWorld()->DistanceToFocus(this);
    C2dActor* focus = GetWorld()->GetFocus();
    switch (state) {
    case 0:
        // stand; after 100 ticks walk off in a random direction
        if (m_tick > 100) {
            SetState(1);
            m_rot.y = Rand(360);
        }
        if (m_tick > 20 && dist < 30.0f) {
            SetState(1);
            FaceTo(focus->m_pos.x, focus->m_pos.z);
        }
        break;
    case 1:
        Walk(m_speed);
        if (m_tick > 100)
            SetState(0);
        if (m_tick > 20 && dist < 30.0f) {
            SetState(1);
            FaceTo(focus->m_pos.x, focus->m_pos.z);
        }
        if (abs((int)(m_pos.x - m_destX)) + abs((int)(m_pos.z - m_destZ)) > 120) {
            FaceTo(m_destX, m_destZ);
            SetState(2);
        }
        break;
    case 2:
        // walk back home
        Walk(m_speed / 0.7f);
        if (abs((int)(m_pos.x - m_destX)) + abs((int)(m_pos.z - m_destZ)) < 30)
            SetState(0);
        break;
    }
    return 1;
}

bool CFieldEnemy::Update()
{
    if (m_touched)
        return true;
    ApplyGravity(1.0f);
    Animate();
    MoveWithCollision();
    StateStep(m_state);
    if (g_gameFrame->m_game.m_fade)
        return true;
    CPlayer* player = (CPlayer*)GetWorld()->m_focus;
    if (!player->m_blink && !player->m_inAir
        && GetWorld()->DistanceToFocus(this) < 10.0f
        && !GetFrame()->m_messageState && !GetFrame()->m_choiceCount
        && !GetFrame()->m_playLock) {
        g_gameFrame->Message(this, 0, 0, m_battleLine, m_eventLine);
        m_touched = 1;
        m_visible = 0;
    }
    return true;
}

void CFieldEnemy::Animate()
{
    CActRes* res = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    int dir = PickDirection(m_rot.y);
    switch (m_state) {
    case 0:
        m_baseAction = 0;
        m_action = m_baseAction + dir;
        m_frame = m_tick / 4 % res->GetFrameCount(m_action);
        break;
    case 1:
    case 2:
        m_baseAction = 4;
        m_action = m_baseAction + dir;
        m_frame = m_tick / 4 % res->GetFrameCount(m_action);
        break;
    }
    m_tick++;
    PlayFootstep(m_prevAction, m_prevFrame);
    m_prevAction = m_baseAction;
    m_prevFrame = m_frame;
}

void CFieldEnemy::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
}

// ---------------------------------------------------------------------
// CParticleEffect: one textured quad, spawned by
// CParticleMaker, the weather and a few script effects. Update moves it
// by its motion type m_type and returns false when it is over; the
// context then deletes it. Colours: (a << 28) + 0xFFFFFF puts a 4-bit
// alpha a (0 .. 15) in the top nibble.

IMPLEMENT_FACTORY_NAMED(CParticleEffect, "particleeffect")

CParticleEffect::CParticleEffect()
{
    m_vel.Set(0, 0, 0);
    m_tick = 0;
    m_colour = 0xFFFFFFFF;
    m_width = 32;
    m_height = 32;
    m_angle = 0;
    m_tick = 0;
    m_128 = 0;
    m_scale = 1.0f;
    m_orbitA = 0;
    m_orbitB = 0;
    m_radius = 1.0f;
}

CParticleEffect::~CParticleEffect()
{
}

bool CParticleEffect::Update()
{
    if (m_128 == 10) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        m_texture = "\xbf\xac\xb1\xe2.tga";
#else
        m_texture = "yngi.tga";
#endif
        m_colour = 0xAAFFFFFF;
        m_angle = m_tick % 360;
    } else if (m_128 == 11) {
        // the glowing core: 14 frames, two ticks each
        char buf[80];
        int  frame = m_tick / 2 % 14;
        if (frame < 10)
            sprintf(buf, "core000%d.tga", frame);
        else
            sprintf(buf, "core00%d.tga", frame);
        m_colour = 0xAAFFFFFF;
        m_scale = 3.4f;
        m_texture = buf;
    }

    switch (m_type) {
    case 0:     // falls (drift plus gravity), 100 ticks
        m_pos += m_vel;
        m_vel.y += 0.05f;
        if (m_tick > 100)
            return false;
        break;
    // The fade products are written (x / d) * 16: the 2001 family's /O2 build keeps the
    // two multiplies apart (by 0.02, 0.025 or 0.04, then by -16.0). The /Od releases compile both
    // groupings to the same object.
    case 1:     // fades in over 40 ticks, out after 50, turns slowly
        if (m_tick > 50) {
            int fadeOut = (int)(((100 - m_tick) / 50.0f) * 16.0f);
            m_colour = (fadeOut << 28) + 0xFFFFFF;
        } else if (m_tick < 40) {
            int fadeIn = (int)((m_tick / 40.0f) * 16.0f);
            m_colour = (fadeIn << 28) + 0xFFFFFF;
        } else {
            m_colour = 0xFFFFFFFF;
        }
        m_pos += m_vel;
        if (m_tick % 3 == 0)
            m_angle = m_angle + 1;
        if (m_tick > 100)
            return false;
        break;
    case 2:     // grows and fades out, 50 ticks
        m_width = m_tick + 10;
        m_height = m_tick + 10;
        if (m_tick > 25) {
            // 47 .. 32 here; only the low four bits stay in the colour,
            // so this still fades from 15 to 0
            int fade = (int)(((100 - m_tick) / 25.0f) * 16.0f);
            m_colour = (fade << 28) + 0xFFFFFF;
        } else {
            m_colour = 0xFFFFFFFF;
        }
        if (m_tick > 50)
            return false;
        break;
    case 3:     // spins, grows to 76, shrinks after 60 and fades, 90 ticks
        m_angle = m_angle + 1;
        if (m_angle >= 360)
            m_angle = m_angle - 360;
        if (m_tick > 90)
            return false;
        if (m_tick < 32) {
            m_width = m_tick * 2 + 12;
            m_height = m_width;
        }
        if (m_tick > 60) {
            m_width = -m_tick * 2 + 196;
            m_height = m_width;
            m_colour = m_colour - 0x8000000;
        }
        break;
    case 4:     // drifts, fades and slowly grows, 60 ticks
        m_pos += m_vel;
        m_colour = m_colour - 0x4000000;
        m_height += m_tick % 3 == 0;
        m_width += m_tick % 3 == 0;
        if (m_tick > 60)
            return false;
        break;
    case 5:     // snow: jitters while it falls, until it reaches y 0
        {
            m_colour = 0xFFFFFFFF;
            float jx = Rand(3) / 10.0f;
            float jy = Rand(3) / 10.0f;
            m_pos.x += jx * 0.2f;
            m_pos.y += jy * 0.4f;
            m_pos += m_vel;
            if (m_pos.y > 0.0f)
                return false;
        }
        break;
    case 6:     // fades out after 25 ticks, 50 ticks (both branches alike)
        if (m_tick > 25) {
            int fadeA = (int)(((100 - m_tick) / 25.0f) * 16.0f);
            m_colour = (fadeA << 28) + 0xFFFFFF;
        } else {
            int fadeB = (int)(((100 - m_tick) / 25.0f) * 16.0f);
            m_colour = (fadeB << 28) + 0xFFFFFF;
        }
        if (m_tick > 50)
            return false;
        break;
    case 8:     // wanders randomly on a sphere of radius 6 .. 9 around m_centre
        m_orbitB += Rand(500) / 30.0f;
        m_orbitA += Rand(500) / 30.0f;
        m_radius = Rand(300) / 100.0f + 6.0f;
        m_pos.x = m_centre.x + m_radius * sin(DegToRad(m_orbitA)) * sin(DegToRad(m_orbitB));
        m_pos.y = m_centre.y + m_radius * cos(DegToRad(m_orbitB));
        m_pos.z = m_centre.z + m_radius * cos(DegToRad(m_orbitA)) * sin(DegToRad(m_orbitB));
        break;
    case 9:     // a drop: falls and splashes into nine type 0 particles
        m_pos += m_vel;
        m_vel.y += 0.1f;
        if (GetWorld()->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y) {
            for (int i = 0; i < 9; i++) {
                CParticleEffect* splash = new CParticleEffect;
                splash->m_centre = splash->m_pos = m_pos;
                splash->m_texture = m_texture;
                splash->m_angle = Rand(360);
                splash->m_type = 0;
                splash->m_inAir = 1;
                splash->m_width = m_width * 2 / 3;
                splash->m_height = m_height * 2 / 3;
                splash->m_rot.y = i * 40 + Rand(21) - 10;
                splash->Walk(0.25f);
                splash->m_vel.y = -m_vel.y / 3.0f;
                splash->m_owner = m_owner;
                CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
                ctx->m_effects.push_front(splash);
            }
            return false;
        }
        break;
    case 10:    // as type 1 in dark grey, turning every tick
        if (m_tick > 50) {
            int darkOut = (int)(((100 - m_tick) / 50.0f) * 16.0f);
            m_colour = (darkOut << 28) + 0x222222;
        } else if (m_tick < 40) {
            int darkIn = (int)((m_tick / 40.0f) * 16.0f);
            m_colour = (darkIn << 28) + 0x222222;
        } else {
            m_colour = 0xFF222222;
        }
        m_pos += m_vel;
        m_angle = m_angle + 1;
        if (m_tick > 100)
            return false;
        break;
    case 11:    // circles m_centre at radius 7.5, pulses, leaves a type 12 trail
        m_orbitB += 0.6f;
        m_orbitA += 1.2f;
        m_radius = 7.5f;
        m_pos.x = m_centre.x + m_radius * sin(DegToRad(m_orbitA)) * sin(DegToRad(m_orbitB));
        m_pos.y = m_centre.y + m_radius * cos(DegToRad(m_orbitB));
        m_pos.z = m_centre.z + m_radius * cos(DegToRad(m_orbitA)) * sin(DegToRad(m_orbitB));
        if (m_tick % 32 < 16)
            m_colour = (m_tick % 32 << 24 << 4) + 0xFFFFFF;
        else
            m_colour = 0xFFFFFFFF - ((m_tick % 32 - 16) << 4 << 24);
        if (m_tick % 8 == 0) {
            CParticleEffect* trail = new CParticleEffect;
            trail->m_centre = trail->m_pos = m_pos;
            trail->m_texture = m_texture;
            trail->m_type = 12;
            trail->m_inAir = 1;
            trail->m_owner = m_owner;
            trail->m_width = m_width;
            trail->m_height = m_height;
            CArcturusContext* world = (CArcturusContext*)g_gameFrame->GetContext();
            world->m_effects.push_front(trail);
        }
        break;
    case 12:    // trail: fades out, gone after 15 ticks
        m_colour = 0xFFFFFFFF - (m_tick << 24 << 4);
        if (m_colour <= 0x16FFFFFF)
            return false;
        break;
    }
    m_tick++;
    return true;
}

// Slot 6: queue the quad, centred on the projected position and scaled
// by distance, unless it is off screen. Nothing is drawn on the first
// tick.
void CParticleEffect::Draw(CRC* rc, CMatrix* view)
{
    if (m_tick == 0)
        return;
    int      alpha0;
    float    inv2;
    CVector  vn;
    CScreenVertex scr;      // only the first two floats are written; the name only places it in the /Od frame
    float    scale2;
    float    halfH;
    CTexQuad quad;
    float    halfW;

    vn.Transform(m_pos, *view);
    if (vn.z < CLIP_NEAR + 2.0f)
        vn.z = CLIP_NEAR + 2.0f;
    inv2 = 1.0f / (vn.z - 2.0f);
    scale2 = inv2 * rc->m_projScaleX / 7.0f;
    scr.sx = vn.x * inv2 * rc->m_projScaleX + rc->m_centerX;
    scr.sy = vn.y * inv2 * rc->m_proj08 + rc->m_centerY;
    halfW = m_width * scale2 * m_scale;
    halfH = m_height * scale2 * m_scale;
    quad.top = scr.sy - halfH;
    quad.bottom = scr.sy + halfH;
    quad.left = scr.sx - halfW;
    quad.right = scr.sx + halfW;
    if (rc->m_height < quad.top || quad.bottom < 0.0f
        || rc->m_width < quad.left || quad.right < 0.0f)
        return;
    quad.rhw = inv2;
    quad.tex = g_tgaTextures.Get(m_texture.c_str());
    if (m_128 == 3) {
        alpha0 = 0xFF;
        if (1)
            alpha0 = 0xFF;
        else
            alpha0 = 0x88;
        m_colour = (m_colour & 0xFFFFFF) + (alpha0 << 24);
    }
    quad.colour = m_colour;
    quad.rotation = m_angle;
    rc->QueueTexQuad(quad);
}

// ---------------------------------------------------------------------
// CParticleMaker: the map-placed emitter. While it
// is visible and the focus actor is within 100 units it spawns
// CParticleEffect objects by its emitter type m_type on a tick cadence;
// Draw adds the flame and lens quads of types 2, 3 and 5.

IMPLEMENT_FACTORY_NAMED(CParticleMaker, "particle")

CParticleMaker::CParticleMaker()
{
    m_once = 0;
    m_tick = 0;
    m_count = 0;
    m_max = 20;
}

CParticleMaker::~CParticleMaker()
{
}

bool CParticleMaker::Update()
{
    CParticleEffect* p0;

    if (m_once)
        m_visible = 1;
    if (!m_visible)
        return true;
    float dist = GetWorld()->FlatDistanceToFocus(this);
    if (dist > 100.0f) {
        m_tick++;
        if (m_tick < 0)
            m_tick = 0;
        return true;
    }
    switch (m_type) {
    case 0:     // drops: nine falling wttugi.tga and one rising wtpado.tga
        if (m_tick % 67 == 0) {
            for (int i = 0; i < 9; i++) {
                p0 = new CParticleEffect;
                p0->m_pos = m_pos;
                p0->m_vel.x = Rand(100) / 200.0f - 0.25f;
                p0->m_vel.y = -0.7f;
                p0->m_vel.z = Rand(100) / 200.0f - 0.25f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
                p0->m_texture = "\xb9\xb0\xc6\xa2\xb1\xe2.tga";
#else
                p0->m_texture = "wttugi.tga";
#endif
                p0->m_angle = Rand(360);
                p0->m_type = 0;
                p0->m_width = 16;
                p0->m_height = 16;
                p0->m_owner = this;
                CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
                ctx->m_effects.push_front(p0);
            }
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_pos.y += 4.0f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xb9\xb0\xc6\xc4\xb5\xbf.tga";
#else
            p0->m_texture = "wtpado.tga";
#endif
            p0->m_angle = 0;
            p0->m_type = 2;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 1:     // black smoke
        if (m_tick % 50 == 0) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_type = 1;
            p0->m_vel.x = Rand(100) / 1000.0f - 0.05f;
            p0->m_vel.y = -0.15f;
            p0->m_angle = Rand(360);
            p0->m_vel.z = Rand(100) / 1000.0f - 0.05f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xbf\xac\xb1\xe2.tga";
#else
            p0->m_texture = "yngi.tga";
#endif
            p0->m_colour = 0xFF000000;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 4:     // one orbiting b_particle.tga
        if (m_tick == 0) {
            p0 = new CParticleEffect;
            p0->m_centre = p0->m_pos = m_pos;
            p0->m_texture = "b_particle.tga";
            p0->m_angle = Rand(360);
            p0->m_type = 11;
            p0->m_width = 6;
            p0->m_height = 6;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 5:     // red smoke
        if (m_tick % 10 == 0 && m_count < m_max) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_vel.x = Rand(100) / 1000.0f - 0.05f;
            p0->m_vel.y = -0.125f;
            p0->m_vel.z = Rand(100) / 1000.0f - 0.05f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xbf\xac\xb1\xe2.tga";
#else
            p0->m_texture = "yngi.tga";
#endif
            p0->m_angle = Rand(360);
            p0->m_type = 4;
            p0->m_width = 8;
            p0->m_height = 8;
            p0->m_colour = 0x66FF7766;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 6:     // a fountain of blue drops, every tick
        if (m_count < m_max) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_vel.x = Rand(100) / 50.0f - 1.0f;
            p0->m_vel.y = -0.525f;
            p0->m_vel.z = Rand(100) / 50.0f - 1.0f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xb9\xb0\xc6\xa2\xb1\xe2.tga";
#else
            p0->m_texture = "wttugi.tga";
#endif
            p0->m_angle = Rand(360);
            p0->m_type = 0;
            p0->m_width = 32;
            p0->m_height = 32;
            p0->m_colour = 0xFF8888FF;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 7:     // a jet of foun.tga in the facing direction
        if (m_tick % 2 == 0 && m_count < m_max) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_rot.y = m_rot.y;
            p0->Walk(0.34f);
            p0->m_vel.y = -0.23f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xba\xd0\xbc\xf6.tga";
#else
            p0->m_texture = "foun.tga";
#endif
            p0->m_angle = Rand(360);
            p0->m_type = 0;
            p0->m_width = 16;
            p0->m_height = 16;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 8:     // a flat stream of m_particle.tga in the facing direction
        if (m_tick % 2 == 0 && m_count < m_max) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_rot.y = m_rot.y;
            p0->Walk(0.6f);
            p0->m_vel.y = 0.0f;
            p0->m_texture = "m_particle.tga";
            p0->m_angle = Rand(360);
            p0->m_type = 0;
            p0->m_width = 10;
            p0->m_height = 10;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 9:     // sparkles scattered within 1.5 units
        if (m_tick % 30 == 0 && m_count < m_max) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_pos.x += Rand(300) / 100.0f - 1.5f;
            p0->m_pos.y += Rand(300) / 100.0f - 1.5f;
            p0->m_pos.z += Rand(300) / 100.0f - 1.5f;
            p0->m_texture = "b_particle.tga";
            p0->m_angle = Rand(360);
            p0->m_type = 6;
            p0->m_width = 6;
            p0->m_height = 6;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 10:    // one fixed yngi.tga glow (kind 10)
        if (m_tick == 0) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xbf\xac\xb1\xe2.tga";
#else
            p0->m_texture = "yngi.tga";
#endif
            p0->m_type = 7;
            p0->m_128 = 10;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 11:    // one fixed animated core (kind 11)
        if (m_tick == 0) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_texture = "core0000.tga";
            p0->m_type = 7;
            p0->m_128 = 11;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 12:    // three wandering sparkles
        if (m_tick == 0 || m_tick == 1 || m_tick == 2) {
            p0 = new CParticleEffect;
            p0->m_centre = p0->m_pos = m_pos;
            p0->m_texture = "b_particle.tga";
            p0->m_angle = Rand(360);
            p0->m_type = 8;
            p0->m_width = 6;
            p0->m_height = 6;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 13:    // a falling drop that splashes
        if (m_tick % 90 == 0) {
            p0 = new CParticleEffect;
            p0->m_centre = p0->m_pos = m_pos;
            p0->m_texture = "b_particle.tga";
            p0->m_angle = Rand(360);
            p0->m_type = 9;
            p0->m_inAir = 1;
            p0->m_width = 6;
            p0->m_height = 6;
            p0->m_vel.Set(0, 0, 0);
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 14:    // as type 8 with 64 x 64 quads
        if (m_tick % 2 == 0 && m_count < m_max) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_rot.y = m_rot.y;
            p0->Walk(0.6f);
            p0->m_vel.y = 0.0f;
            p0->m_texture = "m_particle.tga";
            p0->m_angle = Rand(360);
            p0->m_type = 0;
            p0->m_width = 64;
            p0->m_height = 64;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 15:    // dark smoke, 1.7 times the size
        if (m_tick % 90 == 0) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_type = 10;
            p0->m_vel.x = Rand(100) / 1000.0f - 0.05f;
            p0->m_vel.y = -0.15f;
            p0->m_angle = Rand(360);
            p0->m_vel.z = Rand(100) / 1000.0f - 0.05f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xbf\xac\xb1\xe2.tga";
#else
            p0->m_texture = "yngi.tga";
#endif
            p0->m_colour = 0xFF000000;
            p0->m_scale = 1.7f;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 16:    // black smoke, 1.5 times the size
        if (m_tick % 70 == 0) {
            p0 = new CParticleEffect;
            p0->m_pos = m_pos;
            p0->m_type = 1;
            p0->m_vel.x = Rand(100) / 1000.0f - 0.05f;
            p0->m_vel.y = -0.15f;
            p0->m_angle = Rand(360);
            p0->m_vel.z = Rand(100) / 1000.0f - 0.05f;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            p0->m_texture = "\xbf\xac\xb1\xe2.tga";
#else
            p0->m_texture = "yngi.tga";
#endif
            p0->m_colour = 0xFF000000;
            p0->m_scale = 1.5f;
            p0->m_owner = this;
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            ctx->m_effects.push_front(p0);
        }
        break;
    case 30:
        if (m_tick % 8 == 0)
            SpawnEffect(1001);
        break;
    case 31:
        if (m_tick % 5 == 0)
            SpawnEffect(1002);
        break;
    }
    m_tick++;
    if (m_tick < 0)
        m_tick = 0;
    if (m_once) {
        m_visible = 0;
        m_once = 0;
    }
    return true;
}

void CParticleMaker::Draw(CRC* rc, CMatrix* view)
{
    if (!m_visible)
        return;
    if (m_type == 2 || m_type == 3 || m_type == 5) {
        CVector  vec;
        DWORD    col = 0xFFFFFFFF;
        int      theta = 0;
        float    rad = 1.0f;
        char     buf[80];
        CTexture* tex;
        float    rz;
        float    mag;
        CScreenVertex vert;     // only sx and sy are used
        float    halfW, halfH;
        CTexQuad q;

        if (m_type == 5) {
            sprintf(buf, "fire_r0%d.tga", m_tick / 3 % 10);
            col = 0xAAFFFFFF;
        } else {
            sprintf(buf, "fire_w0%d.tga", m_tick / 3 % 10);
        }
        tex = g_tgaTextures.Get(buf);
        vec.Transform(m_pos, *view);
        if (vec.z < CLIP_NEAR + 2.0f)
            vec.z = CLIP_NEAR + 2.0f;
        rz = 1.0f / (vec.z - 2.0f);
        mag = rz * rc->m_projScaleX / 7.0f;
        vert.sx = vec.x * rz * rc->m_projScaleX + rc->m_centerX;
        vert.sy = vec.y * rz * rc->m_proj08 + rc->m_centerY;
        halfW = mag * 32.0f * rad;
        halfH = mag * 32.0f * rad;
        q.top = vert.sy + halfH;
        q.bottom = vert.sy - halfH;
        q.left = vert.sx - halfW;
        q.right = vert.sx + halfW;
        q.rhw = rz;
        q.tex = tex;
        q.colour = col;
        q.rotation = theta;
        rc->QueueTexQuad(q);
        // Three times in four, types 2 and 3 add a lens flare.
        if (Rand(4) && (m_type == 2 || m_type == 3)) {
            tex = g_tgaTextures.Get("lens.tga");
            int r = Rand(40) + 100;
            halfW = r * mag;
            halfH = r * mag;
            q.top = vert.sy + halfH;
            q.bottom = vert.sy - halfH;
            q.left = vert.sx - halfW;
            q.right = vert.sx + halfW;
            q.tex = tex;
            rc->QueueTexQuad(q);
        }
    }
}

void CParticleMaker::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 11:
        if (m_initLine != -1)
            GetFrame()->RunScript(m_initLine, m_name, &m_lines);
        break;
    case 1:
        m_visible = 1;
        break;
    case 2:
        m_visible = 0;
        break;
    case 5:
        m_rot.y = (float)a;
        break;
    case 44:
        m_count++;
        break;
    case 45:
        if (m_count > 0)
            m_count--;
        break;
    case 9:
        m_once = 1;
        break;
    case 46:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

// ---------------------------------------------------------------------
// CSoundSource: a positional sound placed on the
// map. It starts when the focus actor comes within m_radius * 10 and
// stops when it leaves. The start and position calls are empty in this
// build (Wave.h), so only the stop does anything.
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CSoundSource, "sound")

CSoundSource::CSoundSource()
{
    m_first = 1;
}

CSoundSource::~CSoundSource()
{
}

bool CSoundSource::Update()
{
    float dist = GetWorld()->FlatDistanceToFocus(this);

    if (m_radius * 10.0f > dist && m_first && m_visible) {
        m_visible = 0;
        m_first = 0;
        Message(this, 1, 0, 0, 0);
    }
    if (m_radius * 10.0f < dist && m_visible)
        Message(this, 2, 0, 0, 0);
    if (m_radius * 10.0f > dist && !m_visible)
        Message(this, 1, 0, 0, 0);

    if (!m_visible)
        return true;
    return true;
}

void CSoundSource::Draw(CRC* rc, CMatrix* view)
{
}

void CSoundSource::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 11:
        if (m_initLine != -1)
            GetFrame()->RunScript(m_initLine, m_name, &m_lines);
        break;
    case 1:
        if (!m_visible) {
            m_wave->Start(m_volume, 1);
            m_wave->SetPosition(m_pos.x, m_pos.y, m_pos.z);
            m_visible = 1;
        }
        break;
    case 2:
        if (m_visible) {
            m_wave->Stop();
            m_visible = 0;
        }
        break;
    }
}

// ---------------------------------------------------------------------
// CEffectSpr: the emotion icon over an actor
// (actor message 21). It follows the owner 17 units up, plays its
// emotion.act action at one frame per three ticks and removes itself
// after frame 18 or after m_lifetime ticks.
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CEffectSpr, "effectspr")

CEffectSpr::CEffectSpr()
{
    m_state = 0;
    m_owner = 0;
    m_94 = 0;
    m_tick = 0;
    m_lifetime = 100;
}

CEffectSpr::~CEffectSpr()
{
}

bool CEffectSpr::Update()
{
    if (m_state == -1)
        return false;

    switch (m_12C) {
    case 0:
        m_pos = m_owner->m_pos;
        m_pos.y -= 17.0f;
        m_action = m_emotion;
        m_frame = m_tick / 3;
        if (m_frame > 18) {
            m_frame = 18;
            if (m_owner->m_emotion == this)
                m_owner->m_emotion = 0;
            return false;
        }
        if (m_tick > m_lifetime) {
            if (m_owner->m_emotion == this)
                m_owner->m_emotion = 0;
            return false;
        }
        break;
    }

    m_tick++;
    return true;
}

void CEffectSpr::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0x1D:
        // removed (a new icon replaces it)
        m_state = -1;
        if (m_owner->m_emotion == this)
            m_owner->m_emotion = 0;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

void CEffectSpr::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
}

// ---------------------------------------------------------------------
// CSysexCrowd: the anchor of a speech balloon
// (actor message 42). It follows the owner 23 units up and, in Draw,
// works out the screen point; the frame draws the text itself
// (from g_gameFrame->m_crowds).
// ---------------------------------------------------------------------

IMPLEMENT_FACTORY_NAMED(CSysexCrowd, "sysexcrowd")

CSysexCrowd::CSysexCrowd()
{
    m_state = 0;
    m_owner = 0;
    m_94 = 0;
    m_tick = 0;
    m_lifetime = 100;
}

CSysexCrowd::~CSysexCrowd()
{
}

bool CSysexCrowd::Update()
{
    if (m_state == -1 || m_tick > m_lifetime) {
        if (m_owner && m_owner->m_balloon == this)
            m_owner->m_balloon = 0;
        std::list<CSysexCrowd*>& crowds = g_gameFrame->m_crowds;
        std::list<CSysexCrowd*>::iterator it = crowds.begin();
        while (it != crowds.end()) {
            if (*it == this) {
                crowds.erase(it);
                return false;
            }
            it++;
        }
        return false;
    }

    m_pos = m_owner->m_pos;
    m_pos.y -= 23.0f;
    m_tick++;
    return true;
}

void CSysexCrowd::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0x1D:
        if (m_owner->m_balloon == this)
            m_owner->m_balloon = 0;
        m_state = -1;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

void CSysexCrowd::AddPickRect(float x0, float x1, float y0, float y1, int flag)
{
}

void CSysexCrowd::Draw(CRC* rc, CMatrix* view)
{
    CVector v;
    float   inv;
    float   scale;

    v.Transform(m_pos, *view);
    if (v.z < CLIP_NEAR + 2.0f)
        v.z = CLIP_NEAR + 2.0f;
    inv = 1.0f / (v.z - 2.0f);
    scale = inv * rc->m_projScaleX / 7.0f; // computed, not used
    m_textX = (int)(v.x * inv * rc->m_projScaleX + rc->m_centerX);
    m_textY = (int)(v.y * inv * rc->m_proj08 + rc->m_centerY);
}

// ---------------------------------------------------------------------
// CBlurActor: one after-image of a moving actor.
// It copies the source's pose once, fades its alpha over the source's
// afterimage length, and draws the frame tinted by its colour.
// ---------------------------------------------------------------------

CBlurActor::CBlurActor()
{
    m_tick = 0;
}

CBlurActor::~CBlurActor()
{
}

bool CBlurActor::Update()
{
    if (m_tick++ >= m_afterLength)
        return false;
    m_colour = ((m_afterLength - m_tick) * 255 / m_afterLength << 24) + (m_colour & 0xFFFFFF);
    return true;
}

void CBlurActor::CopyFrom(CArcturusActor* src)
{
    m_sprName = src->m_sprName;
    m_resName = src->m_resName;
    m_pos = src->m_pos;
    m_rot = src->m_rot;
    m_action = src->m_action;
    m_frame = src->m_frame;
    m_tick = 0;
    m_colour = src->m_afterColour;
    m_afterLength = src->m_afterLength;
    m_94 = 0;
}

// CArcturusActor::Draw without the visibility test, the error checks,
// the pick rectangles and the shadow; every layer colour is multiplied
// by m_colour.
void CBlurActor::Draw(CRC* rc, CMatrix* view)
{
    CSprRes* sprRes = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    CActRes* anim = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    CVector foot;
    CVector head;
    float feetInv;
    float headInv;
    CScreenVertex vert;     // only sx and sy are used
    float mag;
    CActFrame* frame;
    int i;

    foot.Transform(m_pos, *view);
    head.Transform(m_pos - CVector(0, 10.0f, 0), *view);
    if (foot.z < CLIP_NEAR + 2.0f)
        foot.z = CLIP_NEAR + 2.0f;
    if (head.z < CLIP_NEAR + 2.0f)
        head.z = CLIP_NEAR + 2.0f;
    feetInv = 1.0f / (foot.z - 2.0f);
    headInv = 1.0f / (head.z - 2.0f);
    vert.sx = foot.x * feetInv * rc->m_projScaleX + rc->m_centerX;
    vert.sy = foot.y * feetInv * rc->m_proj08 + rc->m_centerY;
    mag = feetInv * rc->m_projScaleX / 7.0f;

    frame = anim->GetFrame(m_action, m_frame);

    for (i = 0; i < frame->m_layerCount; i++) {
        float fa;
        float left;
        CActLayer* layer;
        DWORD cg;
        float fcrx;
        float fcbx;
        float topn;
        float fca;
        DWORD lg0;
        DWORD cr;
        DWORD cb;
        DWORD ca;
        float right2;
        float fgn;
        float bottom2;
        DWORD lr0;
        DWORD lb0;
        DWORD lat;
        float fcgm;
        DWORD colourx;
        float fr;
        float fb;
        layer = frame->m_layers[i];
        lat = layer->a;
        lr0 = layer->r;
        lg0 = layer->g;
        lb0 = layer->b;
        ca = (m_colour & 0xFF000000) >> 24;
        cr = (m_colour & 0xFF0000) >> 16;
        cg = (m_colour & 0xFF00) >> 8;
        cb = m_colour & 0xFF;
        fa = lat / 255.0f;
        fr = lr0 / 255.0f;
        fgn = lg0 / 255.0f;
        fb = lb0 / 255.0f;
        fca = ca / 255.0f;
        fcrx = cr / 255.0f;
        fcgm = cg / 255.0f;
        fcbx = cb / 255.0f;
        fa *= fca;
        fr *= fcrx;
        fgn *= fcgm;
        fb *= fcbx;
        colourx = ((int)(fa * 255.0f) << 24) + ((int)(fr * 255.0f) << 16)
                     + ((int)(fgn * 255.0f) << 8) + (int)(fb * 255.0f);

        if (i == 1)
            feetInv = headInv;

        if (layer->type == 0) {
            topn = (double)vert.sy + layer->y * mag * layer->scale;
            bottom2 = (double)vert.sy + (layer->y + sprRes->m_frames[layer->index]->m_height) * mag * layer->scale + 1.0;
            if (layer->flags & 1) {
                left = (double)vert.sx + (layer->x + sprRes->m_frames[layer->index]->m_width) * mag * layer->scale;
                right2 = (double)vert.sx + layer->x * mag * layer->scale + 1.0;
#if defined(ARC_RELEASE_ROTP)
                // RotP clips as || of <= so
                // the compiler emits test ah, 0x41 / jnp (the DVD
                // !(a > b && ...) form uses and eax, 0x4100).
                if (rc->m_height <= topn || bottom2 <= 0.0f || rc->m_width <= right2 || left <= 0.0f) {
#else
                if (!(rc->m_height > topn && bottom2 > 0.0f && rc->m_width > right2 && left > 0.0f)) {
#endif
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            } else {
                left = (double)vert.sx + layer->x * mag * layer->scale;
                right2 = (double)vert.sx + (layer->x + sprRes->m_frames[layer->index]->m_width) * mag * layer->scale + 1.0;
#if defined(ARC_RELEASE_ROTP)
                if (rc->m_height <= topn || bottom2 <= 0.0f || rc->m_width <= left || right2 <= 0.0f) {
#else
                if (!(rc->m_height > topn && bottom2 > 0.0f && rc->m_width > left && right2 > 0.0f)) {
#endif
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            }
            CSpritePiece p;
            p.top = topn;
            p.bottom = bottom2;
            p.left = left;
            p.right = right2;
            p.rhw = feetInv - 0.00001f;
            p.rhwHead = headInv - 0.00001f;
            p.frame = sprRes->m_frames[layer->index];
            p.colour = colourx;
            p.rotation = layer->rotation;
            rc->QueueSprite(p);
        } else {
            topn = (double)vert.sy + layer->y * mag * layer->scale;
            bottom2 = (double)vert.sy + (layer->y + sprRes->m_rgbaFrames[layer->index]->m_height) * mag * layer->scale + 1.0;
            if (layer->flags & 1) {
                left = (double)vert.sx + layer->x * mag * layer->scale;
                right2 = (double)vert.sx + (layer->x + sprRes->m_rgbaFrames[layer->index]->m_width) * mag * layer->scale + 1.0;
#if defined(ARC_RELEASE_ROTP)
                if (rc->m_height <= topn || bottom2 <= 0.0f || rc->m_width <= left || right2 <= 0.0f) {
#else
                if (!(rc->m_height > topn && bottom2 > 0.0f && rc->m_width > left && right2 > 0.0f)) {
#endif
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            } else {
                left = (double)vert.sx + (layer->x + sprRes->m_rgbaFrames[layer->index]->m_width) * mag * layer->scale;
                right2 = (double)vert.sx + layer->x * mag * layer->scale + 1.0;
#if defined(ARC_RELEASE_ROTP)
                if (rc->m_height <= topn || bottom2 <= 0.0f || rc->m_width <= right2 || left <= 0.0f) {
#else
                if (!(rc->m_height > topn && bottom2 > 0.0f && rc->m_width > right2 && left > 0.0f)) {
#endif
                    if (frame->m_layerCount == 1)
                        return;
                    continue;
                }
            }
            CRgbaPiece q;
            q.top = topn;
            q.bottom = bottom2;
            q.left = left;
            q.right = right2;
            q.rhw = feetInv - 0.00001f;
            q.rhwHead = headInv - 0.00001f;
            q.frame = sprRes->m_rgbaFrames[layer->index];
            q.colour = colourx;
            q.rotation = layer->rotation;
            rc->QueueRgbaSprite(q);
        }
    }
}
