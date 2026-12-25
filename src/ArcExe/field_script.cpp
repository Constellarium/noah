// field_script.cpp - the field (map) script interpreter: the variable
// helpers, the expression parser of `if` / `elseif` (a copy of the
// battle one with its own token value) and CArcturusFrame::RunScript,
// which runs a map's .scr from a label line for the object that owns it.
// The command chain is too long for one function: the commands it does
// not know go on to a second method, RunScriptMore, and from there to
// the system commands, RunSystemCommand.
//
// The helpers have external linkage and their own names (Field...):
// VC6 emits static functions after the code that uses them, but the
// binary has them in source order before RunScript, and the battle
// interpreter already defines the same helpers under the plain names.

#include "Common.h"
#include "platform/dialogue_history.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "App.h"
#include "DataFile.h"
#include "Texture.h"
#include "Actor.h"
#include "Actor2d.h"
#include "Actor3d.h"
#include "ArcturusActor.h"
#include "Arcturus3dActor.h"
#include "TriggerZone.h"
#include "Item.h"
#include "UI.h"
#include "UiHud.h"
#include "Scrap.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "3dContext.h"
#include "Player.h"
#include "TextRes.h"
#include "Tokenizer.h"
#include "platform/settings.h"
#include "ResMgr.h"
#include "Music.h"
#include "Wave.h"
#include "GameData.h"
#include "Shop.h"
#include "TgaTexture.h"
#include "RC.h"
#include "DispBmp.h"
#include "SceneManager.h"
#include "MacroRes.h"

// E3 2001 is the English demo: "Add to Diary : "
// replaces the Korean diary header. Limited Edition and Jewel keep the Korean.
#if defined(ARC_RELEASE_E3)
#define E3_TEXT(kor, eng) (eng)
#else
#define E3_TEXT(kor, eng) (kor)
#endif

// The original's .bss order is s_tokenValue, g_mapName, g_zone, s_offsky.
// The first .bss group runs in reverse definition order with the
// precompiled header, and the original's static initialiser
// builds g_zone before g_mapName, so g_zone is
// defined first. s_tokenValue follows them; s_offsky is zero-initialised
// and so comes last.
// The name of the trigger zone whose label is running.
std::string g_zone;
// The file name of the map the party is on.
std::string g_mapName;
// The value of the last number or variable token.
static int s_tokenValue;
// Never written, so always "" (`offsky`).
static char s_offsky[4] = "";

int __fastcall FieldGetVar(std::string name);
void __fastcall FieldSetVar(std::string name, int value);

// inc v / dec v
void __fastcall FieldIncVar(std::string name)
{
    FieldSetVar(name, FieldGetVar(name) + 1);
}

void __fastcall FieldDecVar(std::string name)
{
    FieldSetVar(name, FieldGetVar(name) - 1);
}

// add v n / sub v n
void __fastcall FieldAddVar(std::string name, int n)
{
    FieldSetVar(name, FieldGetVar(name) + n);
}

void __fastcall FieldSubVar(std::string name, int n)
{
    FieldSetVar(name, FieldGetVar(name) - n);
}

// Write a script variable. On the field every name is a story
// variable (the session map); the battle prefixes are not special.
void __fastcall FieldSetVar(std::string name, int value)
{
    g_session.m_vars[name] = value;
}

// Read a script variable: #gold, #key (the party owns that many,
// equipped copies included), @partynumber, @name (1 if that character
// is in the party), %name (a level) or a story variable (0 if unset).
int __fastcall FieldGetVar(std::string name)
{
    if (name[0] == '#')
    {
        if (name == "#gold")
            return g_session.m_money;
        return g_session.GetOwnedCount(g_itemTable.FindKey(name.c_str() + 1));
    }
    if (name[0] == '@')
    {
        if (name.find("partynumber") != -1)
            return g_session.m_partySize;
        std::string who(name.c_str() + 1);
        for (int i = 0; i < g_session.m_partySize; i++)
            if (g_session.m_chars[g_session.m_party[i]].m_engName == who)
                return 1;
        return 0;
    }
    if (name[0] == '%')
    {
        std::string who(name.c_str() + 1);
        return g_session.m_chars[g_session.FindCharacter(who)].m_level;
    }
    if (g_session.m_vars.find(name) == g_session.m_vars.end())
        return 0;
    return g_session.m_vars[name];
}

// The next token of an if / elseif expression, as in the battle
// interpreter; names may also hold '_'.
int __fastcall FieldGetToken(const char* text, int* pos)
{
    char eol = 0;
    int nc = 0;
    char buf[80];
    char c;
    int i;

    c = text[(*pos)++];
    while (c > 0 && isspace(c))
        c = text[(*pos)++];

    switch (c)
    {
    case 0:
        return 0x11;
    case '>':
        return 0;
    case '<':
        return 2;
    case '=':
        return 1;
    case '!':
        if (text[*pos] == '=')
        {
            (*pos)++;
            return 13;
        }
        return 3;
    case '&':
        return 4;
    case '|':
        return 5;
    case '(':
        return 6;
    case ')':
        return 7;
    case '+':
        return 8;
    case '-':
        return 9;
    }

    while (((isalnum(c) || c == '#' || c == '-' || c == '_' || c == '@' || c == '%') && c > 0) || c < 0)
    {
        buf[nc++] = c;
        c = text[(*pos)++];
    }
    (*pos)--;
    buf[nc] = 0;

    if (strcmpi(buf, "party") == 0)
        return 10;
    if (strcmpi(buf, "item") == 0)
        return 11;
    if (strcmpi(buf, "if") == 0)
        return 15;
    if (strcmpi(buf, "elseif") == 0)
        return 16;

    i = 0;
    while (i < nc)
    {
        if (!isdigit(buf[i]))
        {
            s_tokenValue = FieldGetVar(buf);
            return 12;
        }
        i++;
    }
    s_tokenValue = atoi(buf);
    return 14;
}

int __fastcall FieldParseOperand(const char* text, int* pos);

// operand [op operand], as in the battle interpreter.
int __fastcall FieldParseCompare(const char* text, int* pos)
{
    int op;
    int x = 0;
    int y = 0;

    x = FieldParseOperand(text, pos);
    op = FieldGetToken(text, pos);
    switch (op)
    {
    case 0x11:
        return x;
    case 2:
        y = FieldParseOperand(text, pos);
        return x < y;
    case 0:
        y = FieldParseOperand(text, pos);
        return x > y;
    case 1:
        y = FieldParseOperand(text, pos);
        return x == y;
    case 13:
        y = FieldParseOperand(text, pos);
        return x != y;
    case 4:
        y = FieldParseOperand(text, pos);
        return x && y;
    case 5:
        y = FieldParseOperand(text, pos);
        return x || y;
    default:
        ShowError("\xbc\xf6\xbd\xc4 \xbf\xc0\xb7\xf9");
        ShowError(text);
        return 0;
    }
}

// !operand, (expression), a number or a variable, optionally followed
// by + or - and one more term.
int __fastcall FieldParseOperand(const char* text, int* pos)
{
    int op;
    int oldPos;
    int x = 0;
    int y = 0;

    op = FieldGetToken(text, pos);
    switch (op)
    {
    case 3:
        x = FieldParseOperand(text, pos);
        if (x)
            return 0;
        else
            return 1;
    case 6:
        x = FieldParseCompare(text, pos);
        op = FieldGetToken(text, pos);
        if (op != 7)
        {
            ShowError("\xb4\xdd\xb4\xc2 \xb0\xfd\xc8\xa3\xb0\xa1 \xba\xfc\xc1\xfc");
            Trace(op);
            Trace(s_tokenValue);
        }
        return x;
    case 7:
        ShowError("\xbc\xf6\xbd\xc4 \xbf\xc0\xb7\xf9" "2");
        break;
    case 12:
    case 14:
        x = s_tokenValue;
    }

    oldPos = *pos;
    op = FieldGetToken(text, pos);
    switch (op)
    {
    case 0x11:
        return x;
    case 8:
        op = FieldGetToken(text, pos);
        y = s_tokenValue;
        return x + y;
    case 9:
        op = FieldGetToken(text, pos);
        y = s_tokenValue;
        return x - y;
    }
    *pos = oldPos;
    return x;
}

// Run the map script from `line` for the object `name` (a map actor,
// a 3D model or a trigger zone), until a command that waits or ends
// the label.
void CArcturusFrame::RunScript(int line, std::string name, CIfStack* ifStack)
{
    int start = line;
    CTokenizer tok;
    CTextRes* lineRes = GetWorld()->m_script;
    while (1)
    {
        std::string text = lineRes->GetLine(line);
        tok.Split(text);
        tok.ToLower();
        if (tok.size())
        {
            if (tok[0] == "if")
            {
                int pos = 0;
                FieldGetToken(lineRes->GetLine(line).c_str(), &pos);
                ifStack->push(FieldParseCompare(lineRes->GetLine(line).c_str(), &pos));
                if (ifStack->top() == 0)
                {
                    // Skip to the else, elseif or endif of this if.
                    int depth = 0;
                    line++;
                    tok.Split(lineRes->GetLine(line));
                    while (tok.size() == 0)
                    {
                        line++;
                        tok.Split(lineRes->GetLine(line));
                    }
                    tok.ToLower();
                    while ((tok[0] != "else" && tok[0] != "elseif" && tok[0] != "endif") || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lineRes->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lineRes->GetLine(line));
                        }
                        tok.ToLower();
                    }
                    line--;
                }
            }
            else if (tok[0] == "else")
            {
                if (!ifStack->empty() && ifStack->top() != 0)
                {
                    // The if part ran: skip to the endif.
                    int depth = 0;
                    while (tok[0] != "endif" || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lineRes->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lineRes->GetLine(line));
                        }
                        tok.ToLower();
                    }
                    // BUG-FIELD-010: `else` after a taken `if` stepped over `endif` without popping the if stack.
                    ifStack->pop();
                }
            }
            else if (tok[0] == "elseif")
            {
                if (!ifStack->empty() && ifStack->top() != 0)
                {
                    // An earlier part ran: skip to the endif.
                    int depth = 0;
                    while (tok[0] != "endif" || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lineRes->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lineRes->GetLine(line));
                        }
                        tok.ToLower();
                    }
                    // BUG-FIELD-010: `elseif` after a taken branch stepped over `endif` without popping the if stack.
                    ifStack->pop();
                    line++;
                    continue;
                }
                int pos = 0;
                FieldGetToken(lineRes->GetLine(line).c_str(), &pos);
                if (!ifStack->empty())
                    ifStack->pop();
                ifStack->push(FieldParseCompare(lineRes->GetLine(line).c_str(), &pos));
                if (ifStack->top() == 0)
                {
                    line++;
                    tok.Split(lineRes->GetLine(line));
                    while (tok.size() == 0)
                    {
                        line++;
                        tok.Split(lineRes->GetLine(line));
                    }
                    tok.ToLower();
                    int depth = 0;
                    while ((tok[0] != "else" && tok[0] != "elseif" && tok[0] != "endif") || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lineRes->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lineRes->GetLine(line));
                        }
                        tok.ToLower();
                    }
                    line--;
                }
            }
            else if (tok[0] == "endif")
            {
                if (!ifStack->empty())
                    ifStack->pop();
            }
            else if (tok[0] == "return")
            {
                // The label ends: tell the owner it may move on.
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 0xe, 0, 0, 0);
                CActor* model = GetWorld()->FindModel(name);
                if (model)
                    model->Message(0, 0xe, 0, 0, 0);
                return;
            }
            else if (tok[0] == "error")
                ShowError(tok[1].c_str());
            else if (tok[0] == "delay")
            {
                // Go on at the next line after `tok[1]` frames.
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 0x11, atoi(tok[1].c_str()), line + 1, 0);
                else
                {
                    CActor* model = GetWorld()->FindModel(name);
                    if (model)
                        model->Message(0, 0x11, atoi(tok[1].c_str()), line + 1, 0);
                    else
                    {
                        CTriggerZone* zone = GetWorld()->FindZone(name);
                        if (zone)
                            zone->SetDelayed(atoi(tok[1].c_str()), line + 1);
                        else
                            ShowError("oops : delay command has no revelant owner");
                    }
                }
                return;
            }
            else if (tok[0] == "setbg4")
            {
                // A background in four pictures, name-0.bmp to name-3.bmp.
                for (int i = 0; i < 5; i++)
                {
                    if (m_pictures[i])
                    {
                        delete m_pictures[i];
                        m_pictures[i] = 0;
                    }
                }
                if (tok.size() > 1)
                {
                    SetCurrentDir(g_texturePath);
                    for (int j = 0; j < 4; j++)
                    {
                        m_pictures[j] = new CTexture;
                        std::string file = tok[1];
                        file.resize(file.size() - 4);
                        char part[256];
                        sprintf(part, "-%d.bmp", j);
                        file += part;
                        m_pictures[j]->LoadTexture(file.c_str());
                    }
                }
            }
            else if (tok[0] == "setsky")
            {
                if (tok.size() == 2)
                    ((CArcturusView*)GetView())->m_skyName = tok[1];
            }
            else if (tok[0] == "offsky")
                ((CArcturusView*)GetView())->m_skyName = s_offsky;
            else if (tok[0] == "setbg")
            {
                for (int i = 0; i < 5; i++)
                {
                    if (m_pictures[i])
                    {
                        delete m_pictures[i];
                        m_pictures[i] = 0;
                    }
                }
                if (tok.size() > 1)
                {
                    SetCurrentDir(g_texturePath);
                    m_pictures[4] = new CTexture;
                    m_pictures[4]->LoadTexture(tok[1].c_str());
                }
            }
            else if (tok[0] == "step")
            {
                if (tok.size() == 1)
                {
                    CActor* actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x2f, line + 1, 0, 0);
                }
                else if (tok.size() == 2)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[1]);
                    if (actor)
                        actor->Message(0, 0x2f, line + 1, 0, 0);
                }
                return;
            }
            else if (tok[0] == "move")
            {
                if (tok.size() == 3)
                {
                    CActor* actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 4, tok.GetNum(1), tok.GetNum(2), line + 1);
                }
                else if (tok.size() == 4)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[1]);
                    if (actor)
                        actor->Message(0, 4, tok.GetNum(2), tok.GetNum(3), line + 1);
                }
                return;
            }
            else if (tok[0] == "move2")
            {
                // Walk to where another actor stands.
                if (tok.size() == 2)
                {
                    CActor* actor = GetWorld()->FindMapActor(name);
                    C2dActor* dest = (C2dActor*)GetWorld()->FindMapActor(tok[1]);
                    if (actor && dest)
                        actor->Message(0, 4, (intptr_t)dest->m_pos.x, (intptr_t)dest->m_pos.z, line + 1);
                }
                else if (tok.size() == 3)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[1]);
                    C2dActor* dest = (C2dActor*)GetWorld()->FindMapActor(tok[2]);
                    if (actor && dest)
                        actor->Message(0, 4, (intptr_t)dest->m_pos.x, (intptr_t)dest->m_pos.z, line + 1);
                }
                return;
            }
            else if (tok[0] == "moveparty")
            {
                if (tok.size() == 3)
                {
                    GetWorld()->m_focus->Message(0, 4, tok.GetNum(1), tok.GetNum(2), 0);
                    return;
                }
                else
                {
                    ShowError("syntax error : moveparty [x] [z]");
                    return;
                }
            }
            else if (tok[0] == "warp")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (tok.size() > 3)
                    g_partyY = tok.GetNum(3);
                else
                    g_partyY = -1.0f;
                if (actor)
                    actor->Message(0, 3, atoi(tok[1].c_str()), tok.GetInt(2), (intptr_t)g_partyY);
            }
            else if (tok[0] == "warpparty")
            {
                if (tok.size() > 3)
                    g_partyY = tok.GetNum(3);
                else
                    g_partyY = -1.0f;
                m_game.m_fade = 1;
                m_game.m_fadeTime = 0;
                m_game.m_warpAngle = g_nextCameraAngle;
                m_game.m_warp.x = tok.GetNum(1);
                m_game.m_warp.y = g_partyY;
                m_game.m_warp.z = tok.GetNum(2);
                return;
            }
            else if (tok[0] == "dir")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 5, atoi(tok[1].c_str()), 0, 0);
            }
            else if (tok[0] == "dirpad")
            {
                // BUG-FIELD-011: initialize angle and skip sending a direction on 5 or invalid values.
                // The number pad as a compass, relative to the camera.
                int yaw = (int)((CArcturusView*)GetView())->GetYaw();
                int angle = yaw;
                bool valid = true;
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                switch (tok.GetInt(2))
                {
                case 3: angle = yaw + 45; break;
                case 2: angle = yaw; break;
                case 1: angle = yaw - 45; break;
                case 6: angle = yaw + 90; break;
                case 5:
                    ShowError("\xba\xb4\xbd\xc5\xbe\xc6 dirpad \xb8\xa6 5 \xb9\xf8\xc0\xb8\xb7\xce \xc7\xcf\xb8\xe9 \xbe\xee\xb5\xf0\xb8\xa6 \xba\xb8\xb3\xc4");
                    valid = false;
                    break;
                case 4: angle = yaw - 90; break;
                case 9: angle = yaw + 135; break;
                case 8: angle = yaw + 180; break;
                case 7: angle = yaw - 135; break;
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
                    if (actor)
                        actor->Message(0, 5, angle, 0, 0);
                }
            }
            else if (tok[0] == "see")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                CActor* other = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(other, 6, 0, 0, 0);
            }
            else if (tok[0] == "see2")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                CActor* other = GetWorld()->FindMapActor(tok[2]);
                if (actor)
                    actor->Message(other, 6, 0, 0, 0);
                else
                {
                    ShowError(tok[1].c_str());
                    ShowError("\xc0\xfc \xb5\xee\xc0\xe5\xc0\xce\xb9\xb0\xc0\xcc \xbe\xc6\xb4\xcf\xb1\xe2 \xb6\xa7\xb9\xae\xbf\xa1 \xb4\xa9\xb1\xb8\xb8\xa6 \xba\xbc \xbc\xf6 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9.");
                }
            }
            else if (tok[0] == "show")
            {
                if (tok.size() > 1)
                {
                    std::string who = tok[1];
                    CActor* actor = GetWorld()->FindMapActor(who);
                    if (actor)
                        actor->Message(0, 1, 0, 0, 0);
                }
                else
                {
                    CActor* actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 1, 0, 0, 0);
                }
            }
            else if (tok[0] == "action")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(0, 0x13, tok.GetInt(2), 0, 0);
            }
            else if (tok[0] == "actionrepeat")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(0, 0x13, tok.GetInt(2), 1, 0);
            }
            else if (tok[0] == "motion")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(0, 0x14, tok.GetInt(2), tok.GetInt(3), 0);
            }
            else if (tok[0] == "setspr")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                int xv;
                int yv;
                if (tok.size() < 4)
                {
                    xv = 0;
                    yv = 0;
                }
                else
                {
                    xv = tok.GetInt(3);
                    // BUG-FIELD-012: `setspr` with four words reads a fifth.
                    yv = (tok.size() > 4) ? tok.GetInt(4) : 0;
                }
                if (actor)
                    actor->Message(0, 0x19, (intptr_t)tok[2].c_str(), xv, yv);
            }
            else if (tok[0] == "stand")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(0, 0x1a, 0, 0, 0);
            }
            else if (tok[0] == "blur")
            {
                int enable = tok.GetNum(1) != 0;
                int color = (tok.GetInt(3) << 16) + (tok.GetInt(4) << 8) + tok.GetInt(5);
                CActor* actor = GetWorld()->FindMapActor(name);
                if (!actor)
                    ShowError("blur : blur\xc7\xd2 \xbc\xf6 \xc0\xd6\xb4\xc2 2D\xbe\xd7\xc5\xcd\xb0\xa1 \xbe\xc6\xb4\xd4");
                if (actor)
                    actor->Message(0, 0x2b, enable, tok.GetNum(2) * 5, color);
            }
            else if (tok[0] == "jump")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(0, 0x1b, tok.GetNum(2) * 100, tok.GetNum(3) * 100, tok.GetNum(4) * 100);
            }
            else if (tok[0] == "hide")
            {
                if (tok.size() > 1)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[1]);
                    if (actor)
                        actor->Message(0, 2, 0, 0, 0);
                }
                else
                {
                    CActor* actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 2, 0, 0, 0);
                }
            }
            else if (tok[0] == "choose")
            {
                // A choice box; the player's pick resumes the owner.
                m_choiceCount = tok.size() - 1;
                for (int i = 0; i < m_choiceCount; i++)
                    m_choiceText[i] = tok[i + 1];
                m_choiceWidth = 0;
                m_choice = 0;
                m_choiceLine = line;
                m_speakerName = name;
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0xc, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
                GetWorld()->m_focus->Message(0, 0xc, 0, 0, 0);
                return;
            }
            else if (tok[0] == "case")
                ;
            else if (tok[0] == "break")
            {
                // The end of a case: skip to the endchoose.
                int depth = 0;
                while (tok[0] != "endchoose" || depth > 0)
                {
                    if (tok[0] == "choose")
                        depth++;
                    if (tok[0] == "endchoose")
                        depth--;
                    line++;
                    tok.Split(lineRes->GetLine(line));
                    while (tok.size() == 0)
                    {
                        line++;
                        tok.Split(lineRes->GetLine(line));
                    }
                    tok.ToLower();
                }
            }
            else if (tok[0] == "shadow")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 0x17, atoi(tok[1].c_str()), 0, 0);
            }
            else if (tok[0] == "opendoor")
            {
                const char* door = tok[1].c_str();
                CActor* model = GetWorld()->FindModel(tok[1].c_str());
                if (!model)
                {
                    ShowError("\xb8\xb5\xc5\xa9\xbf\xa1\xb7\xaf");
                    ShowError(door);
                }
                else if (model)
                {
                    if (tok.size() > 2)
                        model->Message(0, 7, tok.GetInt(2), 0, 0);
                    else
                        model->Message(0, 7, 0, 0, 0);
                }
            }
            else if (tok[0] == "closedoor")
            {
                const char* door = tok[1].c_str();
                CActor* model = GetWorld()->FindModel(tok[1].c_str());
                if (!model)
                {
                    ShowError("\xb8\xb5\xc5\xa9\xbf\xa1\xb7\xaf");
                    ShowError(door);
                }
                else if (model)
                {
                    if (tok.size() > 2)
                        model->Message(0, 8, tok.GetInt(2), 0, 0);
                    else
                        model->Message(0, 8, 0, 0, 0);
                }
            }
            else if (tok[0] == "say" || tok[0] == "shout" || tok[0] == "ear" || tok[0] == "monologue")
            {
                // Show a message; the owner waits for the player.
                if (tok[0] == "say")
                    m_messageStyle = 0;
                else if (tok[0] == "shout")
                    m_messageStyle = 1;
                else if (tok[0] == "ear")
                    // BUG-RSA-018: `ear` is drawn like `monologue`.
                    m_messageStyle = 3;
                else if (tok[0] == "monologue")
                    m_messageStyle = 2;
                else
                    m_messageStyle = 3;
                if (tok.size() > 2)
                    m_portrait = tok[2];
                else
                    m_portrait.erase();
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0xc, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
                GetWorld()->m_focus->Message(0, 0xc, 0, 0, 0);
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
                int count = CountTags(m_messageText.c_str());
                for (int i = 0; i < count; i++)
                {
                    std::string tag = GetTag(m_messageText.c_str(), i);
                    if (noah::settings::current().scriptUppercase)
                    {
                        for (size_t j = 0; j < tag.size(); j++)
                        {
                            if (tag[j] > 0)
                            {
                                if (isupper((unsigned char)tag[j]))
                                    tag[j] = (char)(tag[j] + 0x20);
                            }
                            else
                                j++;
                        }
                    }
                    // BUG-DIARY-001: an unknown <%keyword%> gives -1.
                    int index = g_scrapDict.Find(tag);
                    if (index >= 0 && g_session.m_scrapDiary[index] < 1)
                        g_session.SetScrap(index, 1);
                }
                m_messageChar = 0;
                m_messageTimer = 0;
                return;
            }
            else if (tok[0] == "wait")
            {
                m_messageText.erase();
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0xc, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
                return;
            }
            else if (tok[0] == "close")
            {
                m_messageState = 4;
                m_messageTimer = 0;
                m_message.erase();
                CloseMessage();
                GetWorld()->m_focus->Message(0, 0xd, 0, 0, 0);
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
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0x12, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
            }
            else if (tok[0] == "msg")
            {
                m_message = tok[1];
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0xc, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
                GetWorld()->m_focus->Message(0, 0xc, 0, 0, 0);
                return;
            }
            else if (tok[0] == "getitem")
            {
                // BUG-FIELD-013: guard against missing/unknown item keys instead of indexing -1.
                if (tok.size() < 2)
                {
                    line++;
                    continue;
                }
                m_980 = g_itemTable.FindKey(tok[1].c_str());
                if (m_980 < 0)
                {
                    line++;
                    continue;
                }
                int count = 1;
#if defined(ARC_FAMILY_2001)
                // The 2001 family has the
                // same body as the macro and battle-event getitem
                // (words and literals, no Translate, FindKey twice).
                if (tok.size() > 2)
                {
                    count = tok.GetInt(2);
                    m_message = tok[1] + std::string(" ") + tok[2]
                        + std::string("\xb0\xb3 \xc8\xb9\xb5\xe6");
                }
                else
                    m_message = tok[1] + std::string(" \xc8\xb9\xb5\xe6    ");
                g_session.AddItem(m_980, count);
#if defined(ARC_RELEASE_E3)
                // E3 2001: as the macro getitem, the
                // Korean message is then replaced by an English one with the
                // item's English name, and "a" or "an" for one item. Unlike
                // the macro one, the name lives to the end of the command
                // (its destructor runs after m_focus->Message),
                // and the plural text also ends in "&w ".
                std::string name = g_itemTable.m_names[m_980].name2;
                if (count > 1)
                    m_message = "Got " + tok[2] + " &y" + name + "&w ";
                else if (strchr("aeiou", *name.c_str()))
                    m_message = "Got an &y" + name + "&w ";
                else
                    m_message = "Got a &y" + name + "&w ";
#endif
#else
                m_980 = g_itemTable.FindKey(tok[1].c_str());
                if (tok.size() > 2)
                {
                    count = tok.GetInt(2);
                    m_message = g_itemTable.m_items[m_980]->m_name + std::string(" ")
                        + tok[2] + std::string(Translate("\xc8\xb9\xb5\xe6"));
                }
                else
                    m_message = g_itemTable.m_items[m_980]->m_name
                        + std::string(Translate("\xc8\xb9\xb5\xe6"));
                g_session.AddItem(m_980, count);
#endif
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0xc, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
                GetWorld()->m_focus->Message(0, 0xc, 0, 0, 0);
                return;
            }
            else if (tok[0] == "getgold")
            {
                int gold = atoi(tok[1].c_str());
#if defined(ARC_FAMILY_2001)
                // The 2001 family does not translate, and the text starts with a space
                // (not the copy without the space that other functions use).
                m_message = tok[1] + std::string(" \xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6");
#if defined(ARC_RELEASE_E3)
                // E3 2001: replaced by an English one.
                m_message = "Got &y" + tok[1] + "&w Gields";
#endif
#else
                m_message = tok[1] + std::string(Translate("\xb1\xe6\xb5\xe5 \xc8\xb9\xb5\xe6"));
#endif
                g_session.AddGold(gold);
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_980 = -1;
                m_speakerZone = 0;
                m_speakerModel = 0;
                m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                if (m_speaker)
                    m_speaker->Message(0, 0xc, line + 1, 0, 0);
                else
                {
                    m_speakerZone = GetWorld()->FindZone(name);
                    if (m_speakerZone)
                        m_speakerZone->SetResume(line + 1);
                    else
                    {
                        m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                        if (m_speakerModel)
                            m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                    }
                }
                GetWorld()->m_focus->Message(0, 0xc, 0, 0, 0);
                return;
            }
            else if (tok[0] == "calllibrary")
            {
                // Open the diary entries of library block N.
                g_libraryList.Load(tok.GetInt(1));
                int total = g_libraryList.m_count;
                std::string entry;
                int opened = 0;
                for (int i = 0; i < total; i++)
                {
                    int idx = g_scrapDict.Find(g_libraryList.m_names[i]);
                    // BUG-DIARY-001: an unknown scrap name gives -1.
                    if (idx >= 0 && g_session.m_scrapDiary[idx] == 1)
                    {
                        g_session.SetScrap(idx, 2);
                        entry = g_libraryList.m_names[i];
                        opened++;
                    }
                }
                if (opened)
                {
                    m_headerTimer = 100;
#if defined(ARC_FAMILY_2001)
                    // The 2001 family does not translate, and the text ends with a space.
                    m_headerText = E3_TEXT("\xb4\xd9\xc0\xcc\xbe\xee\xb8\xae\xb3\xbb\xbf\xa1 \xc7\xd7\xb8\xf1 \xc3\xdf\xb0\xa1 : ", "Add to Diary : ") + entry;
#else
                    m_headerText = Translate("\xb4\xd9\xc0\xcc\xbe\xee\xb8\xae\xb3\xbb\xbf\xa1 \xc7\xd7\xb8\xf1 \xc3\xdf\xb0\xa1 :") + entry;
#endif
                    if (tok.size() == 3)
                        m_headerFlag = 1;
                    else
                        m_headerFlag = 0;
                    m_speakerZone = 0;
                    m_speakerModel = 0;
                    m_speaker = (CArcturusActor*)GetWorld()->FindMapActor(name);
                    if (m_speaker)
                        m_speaker->Message(0, 0x12, line + 1, 0, 0);
                    else
                    {
                        m_speakerZone = GetWorld()->FindZone(name);
                        if (m_speakerZone)
                            m_speakerZone->SetResume(line + 1);
                        else
                        {
                            m_speakerModel = (CArcturus3dActor*)GetWorld()->FindModel(name);
                            if (m_speakerModel)
                                m_speakerModel->Message(0, 0xc, line + 1, 0, 0);
                        }
                    }
                }
            }
            else if (tok[0] == "settga")
            {
                if (tok.size() > 1)
                    g_tgaTextures.Get(tok[1].c_str());
            }
            else if (tok[0] == "setangle")
            {
                m_game.m_warpAngle = (float)atoi(tok[1].c_str());
                g_nextCameraAngle = m_game.m_warpAngle;
            }
            else if (tok[0] == "addangle")
            {
                ((CArcturusView*)GetView())->SetGoalYaw(((CArcturusView*)GetView())->GetYaw());
                g_nextCameraAngle = ((CArcturusView*)GetView())->GetYaw();
                // BUG-FIELD-020: a bare `addangle` has no number, and tok[1] reports that as an error.
                g_nextCameraAngle += tok.GetInt(1);
                while (g_nextCameraAngle >= 360.0f)
                    g_nextCameraAngle -= 360.0f;
                while (g_nextCameraAngle < 0.0f)
                    g_nextCameraAngle += 360.0f;
                m_game.m_warpAngle = g_nextCameraAngle;
            }
            else if (tok[0] == "nextangle")
            {
                g_nextCameraAngle = (float)atoi(tok[1].c_str());
                m_game.m_warpAngle = g_nextCameraAngle;
            }
            else if (tok[0] == "setspeed")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 0xf, tok.GetNum(1) * 100, 0, 0);
            }
            else if (tok[0] == "setactspeed")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                // BUG-RSA-029: `setactspeed 0` is not rejected and makes the animation divide by zero.
                int spd = tok.GetInt(1);
                if (actor && spd > 0)
                    actor->Message(0, 0x10, spd, 0, 0);
            }
            else if (tok[0] == "joinparty")
            {
                if (g_session.JoinParty(g_session.FindCharacter(tok[1])))
                {
                    if (g_talking)
                    {
                        g_partyDirty = 1;
                        GetWorld()->RebuildFollowers();
                    }
                    else
                        GetWorld()->RemoveParty();
                    GetWorld()->SpawnParty();
                }
            }
            else if (tok[0] == "leaveparty")
            {
                if (g_talking)
                {
                    g_partyDirty = 1;
                    GetWorld()->RebuildFollowers();
                }
                else
                    GetWorld()->RemoveParty();
                g_session.LeavePlayer(g_session.FindCharacter(tok[1]));
                GetWorld()->SpawnParty();
            }
            else if (tok[0] == "setleader")
            {
                if (g_talking)
                {
                    g_partyDirty = 1;
                    GetWorld()->RebuildFollowers();
                }
                else
                    GetWorld()->RemoveParty();
                g_session.SetLeader(g_session.GetPartySlot(g_session.FindCharacter(tok[1])));
                GetWorld()->SpawnParty();
            }
            else if (tok[0] == "macro")
            {
                // Start a cutscene; the field script ends here.
                m_macro = (CMacroRes*)GetResMgr()->Get(tok[1]);
                m_game.m_nextState = 6;
                break;
            }
            else if (tok[0] == "setnosee")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 0x1e, 0, 0, 0);
            }
            else if (tok[0] == "moveto")
            {
                // Change map; the script ends here.
                if (tok.size() > 2)
                {
                    g_partyX = tok.GetNum(2);
                    g_partyZ = tok.GetNum(3);
                    if (tok.size() > 4)
                        g_partyY = tok.GetNum(4);
                    else
                        g_partyY = -1.0f;
                }
                if (m_game.m_fade >= 3)
                    g_sceneManager.ChangeScene(tok[1]);
                else
                {
                    m_game.m_fade = 2;
                    m_game.m_fadeTime = 0;
                    m_game.m_warp.x = g_partyX;
                    m_game.m_warp.y = g_partyY;
                    m_game.m_warp.z = g_partyZ;
                    m_game.m_warpMap = tok[1].c_str();
                }
                return;
            }
            else if (tok[0] == "emotion")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                {
                    if (tok.size() > 2)
                        actor->Message(0, 0x15, atoi(tok[1].c_str()), tok.GetInt(2), 0);
                    else
                        actor->Message(0, 0x15, atoi(tok[1].c_str()), 0, 0);
                }
            }
            else if (tok[0] == "emotion2")
            {
                CActor* actor = GetWorld()->FindMapActor(tok[1]);
                if (actor)
                    actor->Message(0, 0x15, tok.GetInt(2), 0, 0);
            }
            else if (tok[0] == "setmovetype")
            {
                CActor* actor = GetWorld()->FindMapActor(name);
                if (actor)
                    actor->Message(0, 0x1c, atoi(tok[1].c_str()), 0, 0);
            }
            else if (tok[0] == "lockplay")
                m_playLock = 1;
            else if (tok[0] == "unlockplay")
                m_playLock = 0;
            else if (tok[0] == "pushcamera")
                ((CArcturusView*)GetView())->PushPose();
            else if (tok[0] == "popcamera")
                ((CArcturusView*)GetView())->PopPose();
            else if (tok[0] == "sysex")
            {
                // The screen effects (sysex subcommands).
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
                    CActor* actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x16, tok.GetInt(2), 0, 0);
                }
                else if (tok[1] == "header")
                {
                    // Bug: the slot is not checked.
                    int slot;
                    int time;
                    if (tok.size() >= 4)
                        slot = tok.GetInt(3);
                    else
                        slot = 0;
                    if (tok.size() >= 5)
                        time = tok.GetInt(4);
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
                else if (tok[1] == "quake")
                {
                    m_fxMode = 4;
                    if (tok.size() < 3)
                    {
                        m_quakeAxis = 0;
                        m_quakeScale = 1.0f;
                        m_quakeTime = 200;
                    }
                    // BUG-FIELD-014: 3- and 4-word effect quake lines read out-of-range token indices.
                    else if (tok.size() < 4)
                    {
                        m_quakeAxis = tok.GetInt(2);
                        m_quakeScale = 1.0f;
                        m_quakeTime = 200;
                    }
                    else if (tok.size() < 5)
                    {
                        m_quakeAxis = tok.GetInt(2);
                        m_quakeScale = tok.GetInt(3) / 100.0f;
                        m_quakeTime = 200;
                    }
                    else
                    {
                        m_quakeAxis = tok.GetInt(2);
                        m_quakeScale = tok.GetInt(3) / 100.0f;
                        m_quakeTime = tok.GetInt(4);
                    }
                }
                else if (tok[1] == "stopquake")
                    m_quakeTime = 0;
                else if (tok[1] == "crowd")
                {
                    m_fxCounter = fxCounter;
                    int pos = tok.GetInt(2);
                    int type = tok.GetInt(3);
                    if (pos == 6)
                    {
                        CActor* actor = GetWorld()->FindMapActor(name);
                        if (actor)
                        {
                            if (tok.size() == 6)
                                actor->Message(0, 0x2A, (intptr_t)tok[4].c_str(), type, tok.GetInt(5));
                            else
                                actor->Message(0, 0x2A, (intptr_t)tok[4].c_str(), type, 100);
                        }
                    }
                    else if (pos < 0 || pos > 5)
                    {
                        // Bug: leaves without moving past the line.
                        ShowError("crowd : illegal pos range");
                        return;
                    }
                    else
                    {
                        m_crowdType[pos] = type;
                        m_crowdText[pos] = tok[4];
                        noah::dialogue::rememberPlate(m_crowdText[pos], m_crowdType[pos], 1);
                        if (tok.size() == 6)
                            m_crowdTime[pos] = tok.GetInt(5);
                        else
                            m_crowdTime[pos] = 100;
                    }
                }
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
                    CActor* actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x33, tok.GetInt(2), 0, 0);
                }
                else
                    ShowError("Unknown Sysex");
            }
            else if (tok[0] == "callbattle")
            {
                CArcturusActor* enemy = GetWorld()->FindFieldEnemy(tok[1]);
                if (enemy)
                    g_gameFrame->Message(enemy, 0, 0, enemy->m_battleLine, enemy->m_eventLine);
            }
            else if (tok[0] == "showcompass")
            {
                if (atoi(tok[1].c_str()) == 1)
                    m_compassOn = 1;
                else if (atoi(tok[1].c_str()) == 0)
                    m_compassOn = 0;
            }
            else if (tok[0] == "moveaccel")
            {
                if (tok.size() == 7)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[6].c_str());
                    if (actor)
                    {
                        float v[5];
                        v[0] = tok.GetNum(1);
                        v[1] = tok.GetNum(2);
                        v[2] = tok.GetNum(3);
                        v[3] = tok.GetNum(4);
                        v[4] = tok.GetNum(5);
                        actor->Message(0, 0x22, (intptr_t)v, 0, 0);
                    }
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: ( moveaccel x y z startspeed accel \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7 )  p.s.=>(\xbc\xfd\xc0\xda\xb4\xc2 \xba\xce\xb5\xbf\xbc\xd2\xbc\xf6\xc7\xfc)");
            }
            else if (tok[0] == "setvolume")
                ;
            else if (tok[0] == "releasevolume")
                ;
            else if (tok[0] == "setangle")
            {
                if (tok.size() == 5)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[4].c_str());
                    if (actor)
                    {
                        float x = tok.GetNum(1);
                        float y = tok.GetNum(2);
                        float z = tok.GetNum(3);
                        actor->Message(0, 0x23, (intptr_t)&x, (intptr_t)&y, (intptr_t)&z);
                    }
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setangle x y z \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "setanglespeed")
            {
                if (tok.size() == 5)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[4].c_str());
                    if (actor)
                    {
                        float x = tok.GetNum(1);
                        float y = tok.GetNum(2);
                        float z = tok.GetNum(3);
                        actor->Message(0, 0x24, (intptr_t)&x, (intptr_t)&y, (intptr_t)&z);
                    }
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setanglespeed x y z \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "moveangle")
            {
                if (tok.size() == 5)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[4].c_str());
                    if (actor)
                    {
                        float x = tok.GetNum(1);
                        float y = tok.GetNum(2);
                        float z = tok.GetNum(3);
                        actor->Message(0, 0x25, (intptr_t)&x, (intptr_t)&y, (intptr_t)&z);
                    }
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: moveangle x y z \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "rotateforever")
            {
                if (tok.size() == 2)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[1].c_str());
                    if (actor)
                        actor->Message(0, 0x27, 0, 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: rotateforever \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "stoprotate")
            {
                if (tok.size() == 2)
                {
                    CActor* actor = GetWorld()->FindMapActor(tok[1].c_str());
                    if (actor)
                        actor->Message(0, 0x26, 0, 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: stoprotate \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "addaction")
            {
                if (tok.size() == 4 || tok.size() == 5)
                {
                    CActor* actor;
                    if (tok.size() == 5)
                        actor = GetWorld()->FindMapActor(tok[4].c_str());
                    else
                        actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x28, atoi(tok[1].c_str()), tok.GetInt(2), tok.GetInt(3));
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: addaction \xbe\xd7\xbc\xc7\xb9\xf8\xc8\xa3 \xbd\xc3\xc0\xdb\xc7\xc1\xb7\xa1\xc0\xd3\xb9\xf8\xc8\xa3 \xb3\xa1\xc7\xc1\xb7\xb9\xc0\xd3\xb9\xf8\xc8\xa3 \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7(\xbd\xe1\xb5\xb5\xb5\xc7\xb0\xed \xbe\xc8\xbd\xe1\xb5\xb5\xb5\xca)");
            }
            else if (tok[0] == "setaction")
            {
                // The actor name is optional; the script owner by default.
                if (tok.size() == 2 || tok.size() == 3)
                {
                    CActor* actor;
                    if (tok.size() == 3)
                        actor = GetWorld()->FindMapActor(tok[2].c_str());
                    else
                        actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x13, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setaction \xbe\xd7\xbc\xc7\xb9\xf8\xc8\xa3 \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7(\xbd\xe1\xb5\xb5\xb5\xc7\xb0\xed \xbe\xc8\xbd\xe1\xb5\xb5\xb5\xca)");
            }
            else if (tok[0] == "setactionspeed")
            {
                // The actor name is optional; the script owner by default.
                if (tok.size() == 2 || tok.size() == 3)
                {
                    CActor* actor;
                    if (tok.size() == 3)
                        actor = GetWorld()->FindMapActor(tok[2].c_str());
                    else
                        actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x29, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setactionspeed \xbe\xd7\xbc\xc7\xbc\xd3\xb5\xb5(1 \xc0\xcc\xb0\xa1\xc0\xe5\xba\xfc\xb8\xa7) \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7(\xbd\xe1\xb5\xb5\xb5\xc7\xb0\xed \xbe\xc8\xbd\xe1\xb5\xb5\xb5\xca)");
            }
            else if (tok[0] == "setrepeattype")
            {
                // The actor name is optional; the script owner by default.
                if (tok.size() == 2 || tok.size() == 3)
                {
                    CActor* actor;
                    if (tok.size() == 3)
                        actor = GetWorld()->FindMapActor(tok[2].c_str());
                    else
                        actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x32, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setrepeattype \xbc\xfd\xc0\xda(0==\xc7\xd1\xb9\xf8\xb8\xb8 1== \xb0\xe8\xbc\xd3\xb9\xdd\xba\xb9) \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7(\xbd\xe1\xb5\xb5\xb5\xc7\xb0\xed \xbe\xc8\xbd\xe1\xb5\xb5\xb5\xca)");
            }
            else if (tok[0] == "setframe")
            {
                // The actor name is optional; the script owner by default.
                if (tok.size() == 2 || tok.size() == 3)
                {
                    CActor* actor;
                    if (tok.size() == 3)
                        actor = GetWorld()->FindMapActor(tok[2].c_str());
                    else
                        actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x30, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: setframe \xc7\xc1\xb7\xb9\xc0\xd3\xb9\xf8\xc8\xa3 \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7(\xbd\xe1\xb5\xb5\xb5\xc7\xb0\xed \xbe\xc8\xbd\xe1\xb5\xb5\xb5\xca)");
            }
            else if (tok[0] == "stopaction")
            {
                // The actor name is optional; the script owner by default.
                if (tok.size() == 2 || tok.size() == 3)
                {
                    CActor* actor;
                    if (tok.size() == 3)
                        actor = GetWorld()->FindMapActor(tok[2].c_str());
                    else
                        actor = GetWorld()->FindMapActor(name);
                    if (actor)
                        actor->Message(0, 0x31, atoi(tok[1].c_str()), 0, 0);
                    else
                        ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: stopaction \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7(\xbd\xe1\xb5\xb5\xb5\xc7\xb0\xed \xbe\xc8\xbd\xe1\xb5\xb5\xb5\xca)");
            }
            else if (!RunScriptMore(tok, line, name, ifStack))
                return;
        }
        line++;
    }
}

// The second half of the interpreter's command chain (the
// physics messages, action mode, particle makers, experience and the
// title screen). Anything it does not know goes on to RunSystemCommand;
// it returns 0 only when that one says the script has to stop.
int CArcturusFrame::RunScriptMore(CTokenizer& tok, int line, std::string& name, CIfStack* ifStack)
{
    if (tok[0] == "gravity")
    {
        CActor* actor = GetWorld()->FindMapActor(name);
        if (actor)
            actor->Message(0, 0x34, 0, 0, 0);
    }
    else if (tok[0] == "nogravity")
    {
        CActor* actor = GetWorld()->FindMapActor(name);
        if (actor)
            actor->Message(0, 0x35, 0, 0, 0);
    }
    else if (tok[0] == "gravityfactor")
    {
        if (tok.size() == 2)
        {
            CActor* actor = GetWorld()->FindMapActor(name);
            float f = tok.GetNum(1);
            if (actor)
                actor->Message(0, 0x36, (intptr_t)&f, 0, 0);
        }
        else
            // BUG-RSA-015: misspelled error string.
            ShowError("Syntax Error In gravityfactor");
    }
    else if (tok[0] == "frictionfactor")
    {
        if (tok.size() == 2)
        {
            CActor* actor = GetWorld()->FindMapActor(name);
            float f = tok.GetNum(1);
            if (actor)
                actor->Message(0, 0x39, (intptr_t)&f, 0, 0);
        }
        else
            ShowError("Syntax Error In frictionfactor");
    }
    else if (tok[0] == "springfactor")
    {
        if (tok.size() == 2)
        {
            CActor* actor = GetWorld()->FindMapActor(name);
            float f = tok.GetNum(1);
            if (actor)
                actor->Message(0, 0x38, (intptr_t)&f, 0, 0);
        }
        else
            ShowError("Syntax Error In springfactor");
    }
    else if (tok[0] == "rsxeffect")
    {
        if (tok.size() == 2)
        {
            CActor* actor = GetWorld()->FindMapActor(name);
            if (actor)
                actor->Message(0, 0x3a, atoi(tok[1].c_str()), 0, 0);
        }
        else
            ShowError("Syntax Error In rsxeffect");
    }
    else if (tok[0] == "alphawhenopaque")
    {
        if (tok.size() == 2)
        {
            CActor* actor = GetWorld()->FindMapActor(name);
            if (actor)
                actor->Message(0, 0x3b, atoi(tok[1].c_str()), 0, 0);
        }
        else
            ShowError("Syntax Error In alphawhenopaque");
    }
    else if (tok[0] == "setmovespeed")
    {
        if (tok.size() == 4)
        {
            CActor* actor = GetWorld()->FindMapActor(name);
            if (actor)
            {
                float v[5];
                v[0] = tok.GetNum(1);
                v[1] = tok.GetNum(2);
                v[2] = tok.GetNum(3);
                actor->Message(0, 0x37, (intptr_t)v, 0, 0);
            }
            else
                ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xbe\xd7\xc5\xcd \xc0\xcc\xb8\xa7!!!");
        }
        else
            ShowError("\xb9\xae\xb9\xfd: setspeed x y z");
    }
    else if (tok[0] == "actionmode")
    {
        if (tok.size() == 2)
        {
            g_actionMode = tok.GetInt(1);
            if (g_actionMode == 0)
            {
                // Leaving action mode shows the whole party again.
                int n = GetWorld()->m_party.size();
                std::list<CPlayer*>::iterator it = GetWorld()->m_party.begin();
                while (it != GetWorld()->m_party.end())
                {
                    CPlayer* player = *it;
                    player->m_visible = 1;
                    it++;
                }
            }
        }
        else
            ShowError("Syntax Error: actionmode (1==On or 0==Off)");
    }
    else if (tok[0] == "activate")
    {
        if (tok.size() == 2)
        {
            // BUG-FIELD-015: field `activate` wakes the script's own actor.
            CActor* maker = GetWorld()->FindMapActor(tok[1]);
            if (maker)
                maker->Message(0, 9, 0, 0, 0);
            else
                ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xc6\xc4\xc6\xbc\xc5\xac\xb8\xde\xc0\xcc\xc4\xbf \xc0\xcc\xb8\xa7");
        }
        else
            ShowError("\xb9\xae\xb9\xfd: activate \xc6\xc4\xc6\xbc\xc5\xac\xb8\xde\xc0\xcc\xc4\xbf\xc0\xcc\xb8\xa7");
    }
    else if (tok[0] == "giveexp")
    {
        if (tok.size() == 3)
        {
            int from = g_session.FindCharacter(tok[1]);
            int to = g_session.FindCharacter(tok[2]);
            g_session.m_chars[to].CopyFrom(&g_session.m_chars[from]);
        }
        else
            ShowError("\xb9\xae\xb9\xfd: giveexp \xc1\xd6\xb4\xc2\xbb\xe7\xb6\xf7\xc0\xcc\xb8\xa7 \xb9\xde\xb4\xc2\xbb\xe7\xb6\xf7\xc0\xcc\xb8\xa7");
    }
    else if (tok[0] == "averageexp")
    {
        if (tok.size() == 2)
        {
            int to = g_session.FindCharacter(tok[1]);
            int i;
            int totalExp = 0;
            for (i = 0; i < g_session.m_partySize; i++)
                totalExp += g_session.m_chars[g_session.m_party[i]].GetExp();
            g_session.m_chars[to].SetExp(totalExp / g_session.m_partySize);
        }
        else
            // BUG-RSA-015: misspelled error string.
            ShowError("\xb9\xae\xb9\xfd: averageexp \xb9\xde\xb4\xc2\xbb\xe7\xb6\xf7\xc0\xcc\xb8\xa7");
    }
    else if (tok[0] == "calltitle")
        g_sceneManager.ChangeScene("title");
    else if (!RunSystemCommand(tok, line))
        return 0;
    return 1;
}

// The commands the field script shares with the cutscene
// macros (macro_frame.cpp calls this with line -1): variables, items and
// gold, the shop and menu screens, fog, the world map, time attack,
// magic and skills, movies, music, the player's facing, fades, weather,
// the item stash and the diary. Returns 0 for an unknown command (after
// its popups), so the field script stops there.
int CArcturusFrame::RunSystemCommand(CTokenizer& tok, int line)
{
    if (tok[0] == "inc")
        FieldIncVar(tok[1]);
    else if (tok[0] == "print")
        Trace(FieldGetVar(tok[1]));
    else if (tok[0] == "dec")
        FieldDecVar(tok[1]);
    else if (tok[0] == "add")
        FieldAddVar(tok[1], tok.GetInt(2));
    else if (tok[0] == "sub")
        FieldSubVar(tok[1], tok.GetInt(2));
    else if (tok[0] == "set")
        FieldSetVar(tok[1], tok.GetInt(2));
    else if (tok[0] == "closebmp")
    {
        m_dispBmpOn = 0;
        m_7AC = 0;
        m_7C4 = 0;
        g_dispBmp.Release();
    }
    else if (tok[0] == "showbmp")
    {
        m_7C4 = 0;
        m_dispBmpOn = 1;
        m_7AC = (CBitmapRes*)GetResMgr()->Get(tok[1]);
        g_dispBmp.Release();
        g_dispBmp.Load(m_7AC);
        m_7AC = 0;
    }
    else if (tok[0] == "dispbmp")
    {
        m_7C4 = 300;
        m_7AC = (CBitmapRes*)GetResMgr()->Get(tok[1]);
        g_dispBmp.Load(m_7AC);
    }
    else if (tok[0] == "dropitem")
    {
        int count = 1;
        if (tok.size() > 2)
            count = tok.GetInt(2);
        g_session.DropItem(g_itemTable.FindKey(tok[1].c_str()), count);
    }
    else if (tok[0] == "dropgold")
    {
        int gold = atoi(tok[1].c_str());
        g_session.DropGold(gold);
    }
    else if (tok[0] == "callshop")
    {
        m_game.m_shopNumber = atoi(tok[1].c_str());
        m_game.m_callMode = tok.GetInt(2);
        m_game.m_shopKind = tok.size() == 4 ? tok.GetInt(3) : 0;
        ChangeState(4);
    }
    else if (tok[0] == "callitembox")
    {
        m_game.m_callMode = 1;
        ChangeState(7);
    }
    else if (tok[0] == "callparty")
    {
        m_game.m_callMode = 2;
        ChangeState(7);
    }
    else if (tok[0] == "callsave")
    {
        m_game.m_callMode = 3;
        ChangeState(7);
    }
    else if (tok[0] == "callload")
    {
        m_game.m_callMode = 4;
        ChangeState(7);
    }
    else if (tok[0] == "callscenarioselect")
    {
        if (tok.size() == 2)
        {
            m_game.m_scenarioAct = tok.GetInt(1);
            ChangeState(9);
        }
        else
            ShowError("\xb9\xae\xb9\xfd : callscenarioselect [1|2]");
    }
    else if (tok[0] == "setresource")
    {
        // Loads (and so caches) a resource ahead of time.
        if (tok.size() > 1)
            GetResMgr()->Get(tok[1]);
    }
    else if (tok[0] == "setfog")
    {
        if (atoi(tok[1].c_str()) == 0)
            m_rc->SetFog(0);
        else
        {
            int startPct = tok.GetInt(2);
            int endPct = tok.GetInt(3);
            float startDist = startPct / 100.0f;
            float endDist = endPct / 100.0f;
            // BUG-FIELD-016: check the 0-100 range before dividing by 100.
            if (startPct < 0 || startPct > 100)
            {
                ShowError("\xb0\xc5\xb8\xae\xb4\xc2 0 \xba\xce\xc5\xcd 100 \xbb\xe7\xc0\xcc \xc0\xd4\xb4\xcf\xb4\xd9.");
                ShowError("\xb9\xae\xb9\xfd: setfog\t\xbd\xba\xc0\xa7\xc4\xa1   \xbe\xc8\xb0\xb3\xbd\xc3\xc0\xdb\xb0\xc5\xb8\xae   \xbe\xc8\xb0\xb3\xb3\xa1\xb0\xc5\xb8\xae\t\xbe\xcb\xc1\xe3\xba\xf1\xb0\xaa");
            }
            if (endPct < 0 || endPct > 100)
            {
                ShowError("\xb0\xc5\xb8\xae\xb4\xc2 0 \xba\xce\xc5\xcd 100 \xbb\xe7\xc0\xcc \xc0\xd4\xb4\xcf\xb4\xd9.");
                ShowError("\xb9\xae\xb9\xfd: setfog\t\xbd\xba\xc0\xa7\xc4\xa1   \xbe\xc8\xb0\xb3\xbd\xc3\xc0\xdb\xb0\xc5\xb8\xae   \xbe\xc8\xb0\xb3\xb3\xa1\xb0\xc5\xb8\xae\t\xbe\xcb\xc1\xe3\xba\xf1\xb0\xaa");
            }
            g_fogStart = startDist;
            g_fogEnd = endDist;
            g_fogDensity = 0.33f;
            g_fogColor = (tok.GetInt(4) << 16) + (tok.GetInt(5) << 8) + atoi(tok[6].c_str());
            m_rc->SetFog(1);
            m_rc->ApplyFog();
        }
    }
    else if (tok[0] == "callmap")
    {
        // Remember the map to come back to, then open the world map.
        g_mapName = g_sceneManager.GetSceneName();
        g_sceneManager.ChangeScene("worldmap");
    }
    else if (tok[0] == "clearworldmappoint")
        ClearWorldMapPoints();
    else if (tok[0] == "addworldmappoint")
    {
        if (tok.size() == 2)
            AddWorldMapPoint(tok[1]);
        else
            ShowError("Syntax Error in addworldmappoint [\xbf\xf9\xb5\xe5\xb8\xca\xb8\xed]");
    }
    else if (tok[0] == "addcompasspoint")
    {
        if (tok.size() == 4)
        {
            // No check against the 20 records.
#if defined(ARC_FAMILY_2001)
            // The 2001 family does not translate and does not copy through c_str(): RunSystemCommand
            // assigns the word itself.
            m_records[m_compassCount].m_text = tok[1];
#else
            m_records[m_compassCount].m_text = std::string(Translate(tok[1].c_str()));
#endif
            m_records[m_compassCount].m_00 = tok.GetInt(2);
            m_records[m_compassCount].m_04 = tok.GetInt(3);
            m_compassCount++;
        }
        else
            ShowError("Syntax Error in addcompasspoint [\xc1\xf6\xbf\xaa\xb8\xed] [\xc1\xf6\xc1\xa1x\xc1\xc2\xc7\xa5] [\xc1\xf6\xc1\xa1z\xc1\xc2\xc7\xa5]");
    }
    else if (tok[0] == "begintimeattack")
    {
        if (tok.size() == 2)
        {
            int now = g_session.GetClock();
            g_timeAttackOn = 1;
            g_timeAttackStart = now;
            g_timeAttackEnd = now + atoi(tok[1].c_str());
        }
        else
            ShowError("Syntax Error: begintimeattack \xbd\xc3\xb0\xa3(\xc3\xca\xb4\xdc\xc0\xa7)");
    }
    else if (tok[0] == "endtimeattack")
    {
        g_timeAttackOn = 0;
        g_timeAttackStart = 0;
        g_timeAttackEnd = 0;
    }
    else if (tok[0] == "healall")
        g_session.HealAll();
    else if (tok[0] == "addmagic")
    {
        if (tok.size() == 3)
        {
            int id = g_session.FindCharacter(tok[1]);
            g_session.AddMagic(id, tok[2]);
        }
        else
            ShowError("\xb9\xae\xb9\xfd: addmagic  \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7  \xb8\xb6\xb9\xfd\xc0\xcc\xb8\xa7");
    }
    else if (tok[0] == "addskill")
    {
        if (tok.size() == 3)
        {
            int id = g_session.FindCharacter(tok[1]);
            g_session.LearnSkill(id, tok[2]);
        }
        else
            ShowError("\xb9\xae\xb9\xfd: addskill  \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7  \xb8\xb6\xb9\xfd\xc0\xcc\xb8\xa7");
    }
    else if (tok[0] == "disablediary")
        m_menuAllowed = 0;
    else if (tok[0] == "enablediary")
        m_menuAllowed = 1;
    else if (tok[0] == "playavi")
    {
        if (tok.size() == 2)
        {
            std::string path = "movie\\" + tok[1];
            if (m_avi.Open(path.c_str()))
            {
                m_avi.Start();
                m_moviePlaying = 1;
            }
        }
        else
            ShowError("Syntax Error: playavi avifilename.avi");
    }
    else if (tok[0] == "setblock")
    {
        C3dActor* model = (C3dActor*)GetWorld()->FindModel(tok[1]);
        if (model)
            model->m_blockType = tok.GetInt(2);
        else
            ShowError("Usage : setblock [\xb0\xc7\xb9\xb0\xb8\xed] [1|0]");
    }
    else if (tok[0] == "playcd")
    {
        if (tok.size() == 3)
        {
            int disc = tok.GetInt(1);
#if defined(ARC_RELEASE_CHINA)
            // China: no disc
            // check here, as in the battle script's playcd.
#else
            if (!CheckMusicDisc(disc))
                AskDisc(disc);
#endif
            PlayMusic(disc, tok.GetInt(2));
        }
        else
            ShowError("Syntax Error : playcd");
    }
    else if (tok[0] == "stopcd")
        StopMusic();
    else if (tok[0] == "playwave")
        PlayWave(tok[1].c_str());
    else if (tok[0] == "setplayerangle")
        g_arrivalFacing = atoi(tok[1].c_str());
    else if (tok[0] == "addplayerangle")
    {
        if (GetWorld()->GetFocus())
        {
            g_arrivalFacing = GetWorld()->GetFocus()->m_rot.y + atoi(tok[1].c_str());
            while (g_arrivalFacing >= 360)
                g_arrivalFacing -= 360;
            while (g_arrivalFacing < 0)
                g_arrivalFacing += 360;
        }
    }
    else if (tok[0] == "setfaded")
    {
        m_game.m_fade = 5;
        m_game.m_fadeTime = 0;
        if (tok.size() > 1)
        {
            int r = atoi(tok[1].c_str());
            int g = tok.GetInt(2);
            int b = tok.GetInt(3);
            m_game.m_fadeColor = (r << 16) + (g << 8) + b;
        }
        else
            m_game.m_fadeColor = 0;
    }
    else if (tok[0] == "fadeout")
    {
        m_game.m_fade = 4;
        m_game.m_fadeTime = 0;
        if (tok.size() > 1)
        {
            int r = atoi(tok[1].c_str());
            int g = tok.GetInt(2);
            int b = tok.GetInt(3);
            m_game.m_fadeColor = (r << 16) + (g << 8) + b;
        }
        else
            m_game.m_fadeColor = 0;
    }
    else if (tok[0] == "fadein")
    {
        m_game.m_fade = 3;
        m_game.m_fadeTime = 0;
        if (tok.size() > 1)
        {
            int r = atoi(tok[1].c_str());
            int g = tok.GetInt(2);
            int b = tok.GetInt(3);
            m_game.m_fadeColor = (r << 16) + (g << 8) + b;
        }
        else
            m_game.m_fadeColor = 0;
    }
    else if (tok[0] == "whiteout")
    {
        m_game.m_fade = 7;
        m_game.m_fadeTime = 0;
    }
    else if (tok[0] == "whitein")
    {
        m_game.m_fade = 6;
        m_game.m_fadeTime = 0;
    }
    else if (tok[0] == "setweather")
    {
        if (atoi(tok[1].c_str()) == 1)
        {
            m_rain.erase(m_rain.begin(), m_rain.end());
            int count = tok.size() > 2 ? tok.GetInt(2) : 50;
            for (int i = 0; i < count; i++)
            {
                CRainDrop drop;
                drop.y = drop.landY = drop.prevY = 0;
                m_rain.push_back(drop);
            }
            m_rainSpeed = tok.size() > 3 ? tok.GetInt(3) : 8;
            m_rainTilt = tok.size() > 4 ? tok.GetInt(4) : 0;
            m_rainWind = tok.size() > 5 ? tok.GetInt(5) : 0;
        }
        else if (atoi(tok[1].c_str()) == 2)
        {
            m_snowAtCamera = 0;
            m_snowFlakes = tok.size() > 2 ? tok.GetInt(2) : 5;
            m_snowFall = tok.size() > 3 ? tok.GetInt(3) : 5;
            m_snowA = tok.size() > 4 ? tok.GetInt(4) : 0;
            m_snowB = tok.size() > 5 ? tok.GetInt(5) : 0;
        }
        SetWeather(atoi(tok[1].c_str()));
    }
    else if (tok[0] == "darkscreen")
    {
        m_game.m_fade = 10;
        m_game.m_fadeTime = 0;
        m_game.m_darkFrom = m_game.m_darkTo;
        if (tok.size() == 2)
        {
            // BUG-RSA-030 / BUG-FIELD-017: `darkscreen` clamps the level after storing it in a byte.
            int darkVal = atoi(tok[1].c_str());
            if (darkVal > 255)
                darkVal = 255;
            if (darkVal < 0)
                darkVal = 0;
            m_game.m_darkTo = (BYTE)darkVal;
        }
        else
            m_game.m_darkTo = 0x80;
    }
    else if (tok[0] == "restorescreen")
    {
        m_game.m_fade = 11;
        m_game.m_fadeTime = 0;
    }
    else if (tok[0] == "enablesupplylimit")
    {
        if (tok.size() == 1)
            FieldSetVar("_disablesupplylimit", 0);
        else
            ShowError("\xb9\xae\xb9\xfd : enablesupplylimit");
    }
    else if (tok[0] == "disablesupplylimit")
    {
        if (tok.size() == 1)
            FieldSetVar("_disablesupplylimit", 1);
        else
            ShowError("\xb9\xae\xb9\xfd : disablesupplylimit");
    }
    else if (tok[0] == "savestate")
    {
        if (tok.size() == 1)
            g_session.SaveState();
        else
            ShowError("\xb9\xae\xb9\xfd : savestate");
    }
    else if (tok[0] == "joinstate")
    {
        if (tok.size() == 1)
            g_session.JoinState();
        else
            ShowError("\xb9\xae\xb9\xfd : joinstate");
    }
    else if (tok[0] == "getdiaryitem")
    {
        int level = atoi(tok[2].c_str());
        int id = g_itemTable.FindNameKey(tok[1]);
        if (g_session.m_itemDiary[id] < level)
            g_session.SetDiaryItem(id, level);
    }
    else if (tok[0] == "getdiarymonster")
    {
        int level = atoi(tok[2].c_str());
        int id = g_monsterTable.FindName(tok[1]);
        if (g_session.m_monsterDiary[id] < level)
            g_session.SetDiaryMonster(id, level);
    }
    else if (tok[0] == "getdiaryscrap")
    {
        // BUG-DIARY-001: an unknown name gives index -1.
        int level = atoi(tok[2].c_str());
        int id = g_scrapDict.Find(tok[1]);
        if (id >= 0 && g_session.m_scrapDiary[id] < level)
            g_session.SetScrap(id, level);
    }
    else if (tok[0] == "callgameover")
    {
        m_game.m_callMode = 3;
        ChangeState(10);
    }
    else if (tok[0] == "disablecdreplay")
        g_stopMusic = true;
    else if (tok[0] == "averageexp")
    {
        if (tok.size() == 2)
        {
            int to = g_session.FindCharacter(tok[1]);
            int i;
            int totalExp = 0;
            for (i = 0; i < g_session.m_partySize; i++)
                totalExp += g_session.m_chars[g_session.m_party[i]].GetExp();
            g_session.m_chars[to].SetExp(totalExp / g_session.m_partySize);
        }
        else
            ShowError("\xb9\xae\xb9\xfd: aveexp \xb9\xde\xb4\xc2\xbb\xe7\xb6\xf7\xc0\xcc\xb8\xa7");
    }
    else if (tok[0] == "calltitle")
        g_sceneManager.ChangeScene("title");
    else
    {
        ShowError("Unknown Command");
        Trace(line);
        ShowError(tok[0].c_str());
        return 0;
    }
    return 1;
}
