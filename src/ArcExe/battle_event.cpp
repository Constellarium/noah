// battle_event.cpp - the battle event scripts: the variable readers and
// writers, the expression parser of `if` / `elseif`, the `event`
// condition test and the interpreter itself, one method of the battle
// frame with every command written inline. The helpers are plain
// functions; all of them take a register argument (__fastcall), as the
// error box helpers do.

#include "Common.h"
#include "platform/dialogue_history.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "App.h"
#include "ArcturusActor.h"
#include "Item.h"
#include "UI.h"
#include "Session.h"
#include "ArcturusFrame.h"
#include "ArcturusView.h"
#include "3dContext.h"
#include "Attr.h"
#include "Player.h"
#include "TextRes.h"
#include "Tokenizer.h"
#include "ResMgr.h"
#include "DispBmp.h"
#include "BattleActor.h"
#include "Music.h"
#include "Wave.h"
#include "GameData.h"
#include "BattleTotals.h"
#include "PlaneConsts.h"

int __fastcall GetVar(std::string name);
void __fastcall SetVar(std::string name, int value);

// Declared in reverse of the original's .bss order (precompiled-header layout).
// Never written, so always "" (the third name of the
// death and random events).
static char s_noName[4];
// The last result of an @actor... or party name lookup
// (-1 = no such actor). Written, never read elsewhere.
int g_resultValue;
// The value of the last number or variable token.
int g_tokenValue;

// The battle result word in the battle totals record (+0x4C),
// set by `endbattle`: g_battleTotals.m_result
// (BattleTotals.h).

// inc v / dec v
void __fastcall IncVar(std::string name)
{
    SetVar(name, GetVar(name) + 1);
}

void __fastcall DecVar(std::string name)
{
    SetVar(name, GetVar(name) - 1);
}

// add v n / sub v n
void __fastcall AddVar(std::string name, int n)
{
    SetVar(name, GetVar(name) + n);
}

void __fastcall SubVar(std::string name, int n)
{
    SetVar(name, GetVar(name) - n);
}

// Write a script variable. The first character picks the kind:
// #gold / #key (an inventory count), %who (a level), @keyword...
// (the actor stats and the story variables) and plain names (the
// battle-local variables). The read-only forms show an error.
void __fastcall SetVar(std::string name, int value)
{
    if (name[0] == '#')
    {
        if (name == "#gold")
            g_session.m_money = value;
        else
        {
            // BUG-BEV-005: #key with an unknown item passes id -1 to SetItemCount.
            int itemId = g_itemTable.FindKey(name.c_str() + 1);
            if (itemId >= 0)
                g_session.SetItemCount(itemId, value);
        }
    }
    else if (name[0] == '%')
    {
        // BUG-BEV-004: %who with an unknown character writes m_chars[-1].m_level.
        std::string who(name.c_str() + 1);
        int charId = g_session.FindCharacter(who);
        if (charId >= 0)
            g_session.m_chars[charId].m_level = value;
        else
            ShowError((who + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
    }
    else if (name[0] == '@')
    {
        if (name.find("itemnumber") != -1)
        {
            // BUG-BEV-005: @itemnumber with an unknown item passes id -1 to SetItemCount.
            std::string key(name.c_str() + 11);
            int itemId = g_session.FindItem(key);
            if (itemId >= 0)
                g_session.SetItemCount(itemId, value);
        }
        else if (name.find("alldead") != -1)
        {
            // BUG-BEV-006: writing @alldead reports "enemynumber" instead of "alldead".
            ShowError("cannot set value alldead");
        }
        else if (name.find("actormaxhp") != -1)
        {
            std::string actorName(name.c_str() + 11);
            if (g_session.IsCharacter(actorName))
            {
                int charId = g_session.FindCharacter(actorName);
                if (charId != -1)
                {
                    g_session.m_chars[charId].m_maxHp = value;
                    return;
                }
            }
            int enemy = g_session.FindEnemy(actorName);
            if (enemy != -1)
            {
                g_session.m_enemies[enemy].m_maxHp = value;
                return;
            }
            ShowError((actorName + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
            return;
        }
        else if (name.find("actorhp") != -1)
        {
            std::string actorName(name.c_str() + 8);
            if (g_session.IsCharacter(actorName))
            {
                int charId = g_session.FindCharacter(actorName);
                if (charId != -1)
                {
                    g_session.m_chars[charId].m_hp = value;
                    return;
                }
            }
            int enemy = g_session.FindEnemy(actorName);
            if (enemy != -1)
            {
                g_session.m_enemies[enemy].m_hp = value;
                return;
            }
#if defined(ARC_RELEASE_ROTP) || defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            // The 2001 family, China and RotP show a "does not exist"
            // error here, the same clause as actormaxhp / actorbp.
            // The DVD just returns.
            ShowError((actorName + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
#else
            return;
#endif
        }
        else if (name.find("actorbp") != -1)
        {
            std::string actorName(name.c_str() + 8);
            if (g_session.IsCharacter(actorName))
            {
                int charId = g_session.FindCharacter(actorName);
                if (charId != -1)
                {
                    g_session.m_chars[charId].m_mp = value;
                    return;
                }
            }
            int enemy = g_session.FindEnemy(actorName);
            if (enemy != -1)
            {
                g_session.m_enemies[enemy].m_bp = value;
                return;
            }
            ShowError((actorName + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
        }
        else if (name.find("enemynumber") != -1)
        {
            ShowError("cannot set value enemynumber");
        }
        else if (name.find("static") != -1)
        {
            std::string var(name.c_str() + 7);
            if (g_session.m_vars.find(var) == g_session.m_vars.end())
            {
                g_session.m_vars[var] = 0;
                g_session.m_vars[var] = value;
            }
            else
                g_session.m_vars[var] = value;
        }
        else
            ShowError("cannot set value partyname");
    }
    else
        g_session.m_battleVars[name] = value;
}

// Read a script variable; the same kinds as SetVar. A missing actor
// shows an error and reads -1; "@name" alone is 1 if that character is
// in the party.
int __fastcall GetVar(std::string name)
{
    if (name[0] == '#')
    {
        if (name == "#gold")
            return g_session.m_money;
        else
        {
            // BUG-BEV-005: #key with an unknown item passes id -1 to GetItemCount.
            int itemId = g_itemTable.FindKey(name.c_str() + 1);
            return itemId >= 0 ? g_session.GetItemCount(itemId) : 0;
        }
    }
    else if (name[0] == '%')
    {
        // BUG-BEV-004: %who with an unknown character reads m_chars[-1].m_level.
        std::string who(name.c_str() + 1);
        int charId = g_session.FindCharacter(who);
        if (charId >= 0)
            return g_session.m_chars[charId].m_level;
        ShowError((who + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
        return 0;
    }
    else if (name[0] == '@')
    {
        if (name.find("itemnumber") != -1)
        {
            // BUG-BEV-005: @itemnumber with an unknown item passes id -1 to GetItemCount.
            std::string key(name.c_str() + 11);
            int itemId = g_session.FindItem(key);
            return itemId >= 0 ? g_session.GetItemCount(itemId) : 0;
        }
        else if (name.find("alldead") != -1)
        {
            return !g_session.IsEnemyStanding();
        }
        else if (name.find("actormaxhp") != -1)
        {
            std::string actorName(name.c_str() + 11);
            if (g_session.IsCharacter(actorName))
            {
                int id = g_session.FindCharacter(actorName);
                if (id != -1)
                    return g_session.m_chars[id].m_maxHp;
            }
            int enemy = g_session.FindEnemy(actorName);
            if (enemy != -1)
                return g_session.m_enemies[enemy].m_maxHp;
            ShowError((actorName + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
            return g_resultValue = -1;
        }
        else if (name.find("actorhp") != -1)
        {
            std::string actorName(name.c_str() + 8);
            if (g_session.IsCharacter(actorName))
            {
                int id = g_session.FindCharacter(actorName);
                if (id != -1)
                    return g_session.m_chars[id].m_hp;
            }
            int enemy = g_session.FindEnemy(actorName);
            if (enemy != -1)
                return g_session.m_enemies[enemy].m_hp;
            ShowError((actorName + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
            return g_resultValue = -1;
        }
        else if (name.find("actorbp") != -1)
        {
            std::string actorName(name.c_str() + 8);
            if (g_session.IsCharacter(actorName))
            {
                int id = g_session.FindCharacter(actorName);
                if (id != -1)
                    return g_session.m_chars[id].m_mp;
            }
            int enemy = g_session.FindEnemy(actorName);
            if (enemy != -1)
                return g_session.m_enemies[enemy].m_bp;
            ShowError((actorName + " \xc0\xcc\xbe\xf8\xc0\xbd").c_str());
            return g_resultValue = -1;
        }
        else if (name.find("enemynumber") != -1)
        {
            return g_session.m_enemyCount;
        }
        else if (name.find("static") != -1)
        {
            std::string var(name.c_str() + 7);
            if (g_session.m_vars.find(var) == g_session.m_vars.end())
            {
                g_session.m_vars[var] = 0;
                return g_session.m_vars[var];
            }
            else
                return g_session.m_vars[var];
        }
        else
        {
            std::string who(name.c_str() + 1);
            for (int i = 0; i < g_session.m_partySize; i++)
                if (g_session.m_chars[g_session.m_party[i]].m_engName == who)
                    return g_resultValue = 1;
            return g_resultValue = 0;
        }
    }
    else
    {
        if (g_session.m_battleVars.find(name) == g_session.m_battleVars.end())
        {
            g_session.m_battleVars[name] = 0;
            return g_session.m_battleVars[name];
        }
        else
            return g_session.m_battleVars[name];
    }
    return 0;
}

// The next token of an if / elseif expression. `*pos` moves past it.
// A number sets g_tokenValue and gives 14; a variable name reads the
// variable into g_tokenValue and gives 12.
int __fastcall GetToken(const char* text, int* pos)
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

    while (((isalnum(c) || c == '#' || c == '-' || c == '@' || c == '%') && c > 0) || c < 0)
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
            g_tokenValue = GetVar(buf);
            return 12;
        }
        i++;
    }
    g_tokenValue = atoi(buf);
    return 14;
}

int __fastcall ParseOperand(const char* text, int* pos);

// operand [op operand]: one comparison or logical operator, no
// precedence; a lone operand is its own value.
int __fastcall ParseCompare(const char* text, int* pos)
{
    int op;
    int x = 0;
    int y = 0;

    x = ParseOperand(text, pos);
    op = GetToken(text, pos);
    switch (op)
    {
    case 0x11:
        return x;
    case 2:
        y = ParseOperand(text, pos);
        return x < y;
    case 0:
        y = ParseOperand(text, pos);
        return x > y;
    case 1:
        y = ParseOperand(text, pos);
        return x == y;
    case 13:
        y = ParseOperand(text, pos);
        return x != y;
    case 4:
        y = ParseOperand(text, pos);
        return x && y;
    case 5:
        y = ParseOperand(text, pos);
        return x || y;
    default:
        ShowError("\xbc\xf6\xbd\xc4 \xbf\xc0\xb7\xf9");
        ShowError(text);
        return 0;
    }
}

// !operand, (expression), a number or a variable, optionally followed
// by + or - and one more term.
int __fastcall ParseOperand(const char* text, int* pos)
{
    int op;
    int oldPos;
    int x = 0;
    int y = 0;

    op = GetToken(text, pos);
    switch (op)
    {
    case 3:
        x = ParseOperand(text, pos);
        if (x)
            return 0;
        else
            return 1;
    case 6:
        x = ParseCompare(text, pos);
        op = GetToken(text, pos);
        if (op != 7)
            ShowError("\xb4\xdd\xb4\xc2 \xb0\xfd\xc8\xa3\xb0\xa1 \xba\xfc\xc1\xfc");
        return x;
    case 7:
        ShowError("\xbc\xf6\xbd\xc4 \xbf\xc0\xb7\xf9" "2");
        break;
    case 12:
    case 14:
        x = g_tokenValue;
    }

    oldPos = *pos;
    op = GetToken(text, pos);
    switch (op)
    {
    case 0x11:
        return x;
    case 8:
        op = GetToken(text, pos);
        y = g_tokenValue;
        return x + y;
    case 9:
        op = GetToken(text, pos);
        y = g_tokenValue;
        return x - y;
    }
    *pos = oldPos;
    return x;
}

// The `event kind a b` test: "death" (enemy a fell), "random" (a
// percent), "condition" (actor a got status b) and the action events
// turn / magicattack / skillattack / itemattack / itemuse / equipuse /
// equiprelease (actor a, target or item b). The battle code raises a
// flag "__" + kind + names; the test consumes it.
int __fastcall TestEvent(std::string kind, std::string a, std::string b)
{
    std::string key("__");

    if (kind == "death")
    {
        key += kind;
        key += a;
        if (g_session.m_eventFlags.find(key) != g_session.m_eventFlags.end())
        {
            if (g_session.m_eventFlags[key] != 0)
            {
                g_session.m_eventFlags[key] = 0;
                return 1;
            }
            else
                return 0;
        }
    }
    else if (kind == "random")
    {
        int percent = atoi(a.c_str());
        if (percent > Rand(100))
            return 1;
        else
            return 0;
    }
    else if (kind == "condition")
    {
        key += kind;
        key += a;
        key += g_statusNames[atoi(b.c_str())];
        if (g_session.m_eventFlags.find(key) != g_session.m_eventFlags.end())
        {
            if (g_session.m_eventFlags[key] != 0)
            {
                g_session.m_eventFlags[key] = 0;
                return 1;
            }
            else
                return 0;
        }
    }
    else
    {
        if (kind != "turn" && kind != "magicattack" && kind != "skillattack"
            && kind != "itemattack" && kind != "itemuse" && kind != "equipuse"
            && kind != "equiprelease")
        {
            ShowError("Unknown event");
            return 0;
        }
        key += kind;
        key += a;
        key += b;
        if (g_session.m_eventFlags.find(key) != g_session.m_eventFlags.end())
        {
            if (g_session.m_eventFlags[key] != 0)
            {
                g_session.m_eventFlags[key] = 0;
                return 1;
            }
            else
                return 0;
        }
    }
    return 0;
}

// The battle event interpreter. Runs the battle script from `line` until
// a line waits for the player or `return` ends the event. `ifStack`
// holds the state of the open if blocks, `eventStack` the result of
// the open event blocks.
void CArcturusFrame::RunBattleEvent(int line, std::stack<int>* ifStack, std::stack<int>* eventStack)
{
    if (line == -1)
    {
        m_eventRunning = 0;
        return;
    }
    int strt = line;
    CTokenizer tok;
    CTextRes* lines = (CTextRes*)GetWorld()->m_script;
    while (1)
    {
        tok.Split(lines->GetLine(line));
        tok.ToLower(true);
        if (tok.size())
        {
            if (tok[0] == "inc")
                IncVar(tok[1]);
            else if (tok[0] == "print")
                Trace(GetVar(tok[1]));
            else if (tok[0] == "error")
                ShowError(tok[1].c_str());
            else if (tok[0] == "dec")
                DecVar(tok[1]);
            else if (tok[0] == "add")
                AddVar(tok[1], tok.GetInt(2));
            else if (tok[0] == "sub")
                SubVar(tok[1], tok.GetInt(2));
            else if (tok[0] == "set")
                SetVar(tok[1], tok.GetInt(2));
            else if (tok[0] == "event")
            {
                int cond;
                if (tok[1] == "death" || tok[1] == "random")
                    cond = TestEvent(tok[1], tok[2], s_noName);
                else
                    cond = TestEvent(tok[1], tok[2], tok[3]);
                eventStack->push(cond);
                if (eventStack->top() == 0)
                {
                    // Skip to the matching endevent.
                    line++;
                    tok.Split(lines->GetLine(line));
                    while (tok.size() == 0)
                    {
                        line++;
                        tok.Split(lines->GetLine(line));
                    }
                    tok.ToLower(true);
                    while (tok[0] != "endevent")
                    {
                        line++;
                        tok.Split(lines->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lines->GetLine(line));
                        }
                        tok.ToLower(true);
                    }
                    line--;
                }
                else
                {
                    GetWorld()->Broadcast(0x2737);
                    m_noEvent = 0;
                }
            }
            else if (tok[0] == "endevent")
                eventStack->pop();
            else if (tok[0] == "return")
            {
                m_messageState = 4;
                m_messageTimer = 0;
                m_message.erase();
                m_messageText.erase();
                CloseMessage();
                m_eventRunning = 0;
                m_noEvent = 1;
                m_eventActor = 0;
                m_eventResume = -1;
                GetWorld()->Broadcast(0x2738);
                return;
            }
            else if (tok[0] == "nofocus")
                ((CArcturusView*)GetView())->m_follow = 0;
            else if (tok[0] == "focus")
            {
                if (tok.size() == 2)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        ((CArcturusView*)GetView())->m_follow = who;
                    if (!who)
                        ShowError("\xbe\xd7\xc5\xcd\xb0\xa1 \xbe\xf8\xbd\xc0\xb4\xcf\xb4\xd9");
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: focus actorName");
            }
            else if (tok[0] == "dispbmp")
            {
                if (tok.size() == 2)
                {
                    m_7C4 = 300;
                    m_7AC = (CBitmapRes*)GetResMgr()->Get(tok[1]);
                    g_dispBmp.Load(m_7AC);
                }
                else
                    ShowError("dispbmp");
            }
            else if (tok[0] == "if")
            {
                int pos = 0;
                GetToken(lines->GetLine(line).c_str(), &pos);
                ifStack->push(ParseCompare(lines->GetLine(line).c_str(), &pos));
                if (ifStack->top() == 0)
                {
                    // BUG-BEV-008: skip blank lines inside skipped if blocks instead of indexing empty tok[0].
                    int depth = 0;
                    line++;
                    tok.Split(lines->GetLine(line));
                    while (tok.size() == 0)
                    {
                        line++;
                        tok.Split(lines->GetLine(line));
                    }
                    tok.ToLower(true);
                    while ((tok[0] != "else" && tok[0] != "elseif" && tok[0] != "endif") || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lines->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lines->GetLine(line));
                        }
                        tok.ToLower(true);
                    }
                    line--;
                }
            }
            else if (tok[0] == "else")
            {
                if (ifStack->top() != 0)
                {
                    // BUG-BEV-008, BUG-BEV-009: skip blank lines and pop ifStack when skipping to endif.
                    int depth = 0;
                    while (tok[0] != "endif" || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lines->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lines->GetLine(line));
                        }
                        tok.ToLower(true);
                    }
                    ifStack->pop();
                }
            }
            else if (tok[0] == "elseif")
            {
                if (ifStack->top() != 0)
                {
                    // BUG-BEV-008, BUG-BEV-009: skip blank lines and pop ifStack when skipping to endif.
                    int depth = 0;
                    while (tok[0] != "endif" || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lines->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lines->GetLine(line));
                        }
                        tok.ToLower(true);
                    }
                    ifStack->pop();
                    line++;
                    continue;
                }
                int pos = 0;
                GetToken(lines->GetLine(line).c_str(), &pos);
                ifStack->pop();
                ifStack->push(ParseCompare(lines->GetLine(line).c_str(), &pos));
                if (ifStack->top() == 0)
                {
                    // BUG-BEV-008: skip blank lines inside skipped elseif blocks.
                    line++;
                    tok.Split(lines->GetLine(line));
                    while (tok.size() == 0)
                    {
                        line++;
                        tok.Split(lines->GetLine(line));
                    }
                    tok.ToLower(true);
                    int depth = 0;
                    while ((tok[0] != "else" && tok[0] != "elseif" && tok[0] != "endif") || depth > 0)
                    {
                        if (tok[0] == "if")
                            depth++;
                        if (tok[0] == "endif")
                            depth--;
                        line++;
                        tok.Split(lines->GetLine(line));
                        while (tok.size() == 0)
                        {
                            line++;
                            tok.Split(lines->GetLine(line));
                        }
                        tok.ToLower(true);
                    }
                    line--;
                }
            }
            else if (tok[0] == "endif")
                ifStack->pop();
            else if (tok[0] == "playcd")
            {
                if (tok.size() == 3)
                {
                    int disc = tok.GetInt(1);
#if defined(ARC_RELEASE_CHINA)
                    // China has no disc check here; PlayMusic follows
                    // GetInt(1) directly.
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
            else if (tok[0] == "move")
            {
                if (tok.size() == 4)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        who->Message(0, 0x271D, tok.GetNum(2), tok.GetNum(3), 0);
                }
                else
                    ShowError("move actorname X Z");
            }
            else if (tok[0] == "move2")
            {
                if (tok.size() == 3)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    CBattleActor* dest = g_session.FindBattleObject(tok[2]);
                    if (who && dest)
                        who->Message(0, 0x2729, (intptr_t)dest, 0, 0);
                }
                else
                    ShowError("move2 actorname destActorName");
            }
            else if (tok[0] == "moveparty")
            {
                if (tok.size() == 3)
                {
                    for (int i = 0; i < g_session.m_partySize; i++)
                    {
                        CBattleActor* who = g_session.m_chars[g_session.m_party[i]].m_battleObj;
                        if (who)
                            who->Message(0, 0x271D, tok.GetNum(1), tok.GetNum(2) + 1.0f, 0);
                    }
                }
                else
                    ShowError("moveparty X Z");
            }
            else if (tok[0] == "jump")
            {
                if (tok.size() == 5)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        who->Message(0, 0x272A, tok.GetNum(2) * 100, tok.GetNum(3) * 100, tok.GetNum(4) * 100);
                }
                else
                    ShowError("jump name\tdx dz power");
            }
            else if (tok[0] == "warp")
            {
                // BUG-BEV-001: warp checked for 2 words and read coordinates from words 1 and 2 instead of 2 and 3.
                if (tok.size() == 4 || tok.size() == 5)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                    {
                        int y = (tok.size() == 5) ? tok.GetInt(4) : -1;
                        who->Message(0, 0x272B, tok.GetInt(2), tok.GetInt(3), y);
                    }
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9:warp");
            }
            else if (tok[0] == "see")
            {
                if (tok.size() == 3)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    CBattleActor* target = g_session.FindBattleObject(tok[2]);
                    if (who && target)
                        who->Message(target, 0x272C, 0, 0, 0);
                    else
                    {
                        ShowError(tok[1].c_str());
                        ShowError(tok[2].c_str());
                    }
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9:see");
            }
            else if (tok[0] == "show")
            {
                if (tok.size() == 2)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        who->Message(0, 0x272D, 0, 0, 0);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9:show actorname");
            }
            else if (tok[0] == "hide")
            {
                if (tok.size() == 2)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        who->Message(0, 0x272E, 0, 0, 0);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9:hide actorname");
            }
            else if (tok[0] == "action")
            {
                if (tok.size() == 3)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        who->Message(0, 0x2730, tok.GetInt(2), 0, 0);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9:action");
            }
            else if (tok[0] == "actionrepeat")
            {
                if (tok.size() == 3)
                {
                    CBattleActor* who = g_session.FindBattleObject(tok[1]);
                    if (who)
                        who->Message(0, 0x2730, tok.GetInt(2), 1, 0);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9:actionrepeat");
            }
            else if (tok[0] == "setspr")
            {
                CBattleActor* who = g_session.FindBattleObject(tok[1]);
                int n1, n2;
                if (tok.size() < 4)
                {
                    n1 = 0;
                    n2 = 0;
                }
                else
                {
                    n1 = tok.GetInt(3);
                    n2 = tok.GetInt(4);
                }
                if (who)
                    who->Message(0, 0x2731, (intptr_t)tok[2].c_str(), n1, n2);
            }
            else if (tok[0] == "motion")
            {
                CBattleActor* who = g_session.FindBattleObject(tok[1]);
                if (who)
                    who->Message(0, 0x272F, tok.GetInt(2), tok.GetInt(3), 0);
            }
            else if (tok[0] == "shadow")
            {
                CBattleActor* who = g_session.FindBattleObject(tok[1]);
                if (who)
                    who->Message(0, 0x2732, tok.GetInt(2), 0, 0);
            }
            else if (tok[0] == "dir")
            {
                CBattleActor* who = g_session.FindBattleObject(tok[1]);
                if (who)
                    who->Message(0, 0x2733, tok.GetInt(2), 0, 0);
            }
            else if (tok[0] == "say" || tok[0] == "shout" || tok[0] == "ear" || tok[0] == "monologue")
            {
                // Show a message and wait: the script goes on at the
                // next line once the player has read it.
                m_eventActor = g_session.FindBattleObject(tok[1]);
                if (m_eventActor)
                    m_game.m_actingMember = m_eventActor;
                else
                    return;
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
                if (tok.size() > 3)
                    m_portrait = tok[3];
                else
                    m_portrait.erase();
                m_eventResume = line + 1;
                if (m_messageState == 0)
                    m_messageState = 1;
                else
                    m_messageState = 2;
                m_messageText = tok[2];
                noah::dialogue::remember(m_messageText, m_messageStyle, m_portrait, m_messageState == 1);
                m_messageChar = 0;
                m_messageTimer = 0;
                return;
            }
            else if (tok[0] == "wait")
            {
                // Wait for a key, then go on at the next line.
                m_messageText.erase();
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                if (m_messageStyle < 0 || m_messageStyle > 3)
                    m_messageStyle = 0;
                m_eventResume = line + 1;
                return;
            }
            else if (tok[0] == "close")
            {
                m_eventActor = 0;
                m_messageState = 4;
                m_messageTimer = 0;
                m_message.erase();
                CloseMessage();
            }
            else if (tok[0] == "header")
            {
                m_headerTimer = 100;
                m_headerText = tok[1];
                noah::dialogue::rememberPlate(m_headerText, 0, 2);
                if (tok.size() == 4)
                    m_headerFlag = 1;
                else
                    m_headerFlag = 0;
            }
            else if (tok[0] == "msg")
            {
                m_message = tok[1];
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_eventActor = g_session.FindBattleObject(tok[1]);
                if (m_eventActor)
                    m_game.m_actingMember = m_eventActor;
                else
                    ShowError(tok[1].c_str());
                m_eventResume = line + 1;
                return;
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
                int gold = tok.GetInt(1);
                g_session.DropGold(gold);
            }
            else if (tok[0] == "getitem")
            {
                // BUG-BEV-007: getitem with fewer than 2 words or an unknown item key used id -1 unchecked.
                if (tok.size() < 2)
                {
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9getitem");
                    line++;
                    continue;
                }
                int itemId = g_itemTable.FindKey(tok[1].c_str());
                if (itemId < 0)
                {
                    line++;
                    continue;
                }
                int count = 1;
                m_980 = itemId;
#if defined(ARC_FAMILY_2001)
                if (tok.size() > 2)
                {
                    count = tok.GetInt(2);
                    m_message = tok[1] + std::string(" ") + tok[2]
                        + std::string("\xb0\xb3 \xc8\xb9\xb5\xe6");
                }
                else
                    m_message = tok[1] + std::string(" \xc8\xb9\xb5\xe6    ");
                g_session.AddItem(itemId, count);
#if defined(ARC_RELEASE_E3)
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
                if (tok.size() > 2)
                {
                    count = tok.GetInt(2);
                    m_message = g_itemTable.m_items[m_980]->m_name + std::string(" ")
                        + tok[2] + std::string(Translate("\xc8\xb9\xb5\xe6"));
                }
                else
                    m_message = g_itemTable.m_items[m_980]->m_name + " "
                        + std::string(Translate("\xc8\xb9\xb5\xe6"));
                g_session.AddItem(m_980, count);
#endif
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_eventResume = line + 1;
                return;
            }
            else if (tok[0] == "getgold")
            {
                int gold = tok.GetInt(1);
#if defined(ARC_FAMILY_2001)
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
                m_messageChar = 0;
                m_messageTimer = 0;
                m_messageState = 5;
                m_980 = -1;
                m_eventResume = line + 1;
                return;
            }
            else if (tok[0] == "emotion")
            {
                CBattleObject* obj = g_session.FindBattleObject(tok[1]);
                if (obj)
                    obj->Message(0, 0x2735, tok.GetInt(2), 0, 0);
            }
            else if (tok[0] == "sysex")
            {
                // The battle screen effects.
                int fxCounter = m_fxCounter;
                m_fxCounter = 0;
                if (tok[1] == "header")
                {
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
                    // BUG-RSA-027: `sysex headerflick` reads its own name as the count.
                    m_headerFlick = abs(tok.GetInt(2));
                else if (tok[1] == "quake")
                {
                    // BUG-BEV-002: sysex quake word-count checks were off by one, reading past tok on 3-4 word lines.
                    m_fxMode = 4;
                    if (tok.size() < 3)
                    {
                        m_quakeAxis = 0;
                        m_quakeScale = 1.0f;
                        m_quakeTime = 200;
                    }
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
                    int pos = tok.GetInt(3);
                    int type = tok.GetInt(4);
                    if (pos == 6)
                    {
                        CBattleObject* obj = g_session.FindBattleObject(tok[2]);
                        if (obj)
                        {
                            if (tok.size() == 7)
                                obj->Message(0, 0x2736, (intptr_t)tok[5].c_str(), type, tok.GetInt(6));
                            else
                                obj->Message(0, 0x2736, (intptr_t)tok[5].c_str(), type, 100);
                        }
                    }
                    else if (pos < 0 || pos > 5)
                    {
                        ShowError("crowd : illegal pos range");
                        return;
                    }
                    else
                    {
                        // BUG-BEV-003: sysex crowd read word 6 when tok.size() == 6 instead of 7.
                        m_crowdType[pos] = type;
                        m_crowdText[pos] = tok[5];
                        noah::dialogue::rememberPlate(m_crowdText[pos], m_crowdType[pos], 1);
                        if (tok.size() == 7)
                            m_crowdTime[pos] = tok.GetInt(6);
                        else
                            m_crowdTime[pos] = 100;
                    }
                }
                else if (tok[1] == "effect")
                {
                    CBattleObject* obj = g_session.FindBattleObject(tok[2]);
                    if (obj)
                        obj->Message(0, 0x33, atoi(tok[3].c_str()), 0, 0);
                    else
                        ShowError("sysex effect : \xbe\xd7\xc5\xcd\xb0\xa1 NULL \xc0\xd3");
                }
                else
                    ShowError("Unknown Sysex");
            }
            else if (tok[0] == "addmagic")
            {
                if (tok.size() == 3)
                {
                    int charId = g_session.FindCharacter(tok[1]);
                    g_session.AddMagic(charId, tok[2]);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: addmagic  \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7  \xb8\xb6\xb9\xfd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "addskill")
            {
                if (tok.size() == 3)
                {
                    int charId = g_session.FindCharacter(tok[1]);
                    g_session.LearnSkill(charId, tok[2]);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd: addskill  \xbe\xd7\xc5\xcd\xc0\xcc\xb8\xa7  \xb8\xb6\xb9\xfd\xc0\xcc\xb8\xa7");
            }
            else if (tok[0] == "gameover")
            {
                m_game.m_fade = 9;
                m_game.m_fadeTime = 0;
            }
            else if (tok[0] == "healall")
            {
                g_session.HealAll();
            }
            else if (tok[0] == "intrudeenemy")
            {
                if (tok.size() == 3)
                {
                    CBattleActor* enemy = GetWorld()->MakeEnemy(tok[1], tok[2]);
                    if (enemy)
                    {
                        enemy->m_groundY = GetWorld()->m_attr->GetHeight(m_game.m_centerX, m_game.m_centerZ);
                        enemy->m_pos.Set(m_game.m_centerX, enemy->m_groundY, m_game.m_centerZ);
#if defined(ARC_RELEASE_ROTP)
                        // xor ecx,ecx; cmp; sete cl, as in Message.
                        enemy->m_battleOn = (int)(m_eventRunning == 0);
#else
                        enemy->m_battleOn = (m_eventRunning == 0);
#endif
                        CBattleActor* target = g_session.RandomPartyFighter();
                        if (target)
                            enemy->FaceTo(target->m_pos.x, target->m_pos.z);
                    }
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9 : intrudeenemy");
            }
            else if (tok[0] == "intrudeplayer")
            {
                // BUG-BEV-011: intrudeplayer continued after reporting the full-party error.
                if (g_session.m_partySize >= 6 && !g_session.IsInParty(tok[1]))
                {
                    ShowError("\xc0\xcc\xc0\xda\xb0\xa1 \xb3\xad\xc0\xd4\xc7\xcf\xb8\xe9 \xbe\xc8\xb5\xc8\xb4\xd9.");
                    return;
                }
                if (tok.size() == 2)
                {
                    if (g_session.FindBattleObject(tok[1]) == NULL)
                    {
                        if (g_session.JoinParty(g_session.FindCharacter(tok[1])))
                        {
                            C2dActor* follow = ((CArcturusView*)GetView())->m_follow;
                            if (g_talking)
                            {
                                g_partyDirty = 1;
                                GetWorld()->RebuildFollowers();
                            }
                            else
                                GetWorld()->RemoveParty();
                            GetWorld()->SpawnParty();
                            ((CArcturusView*)GetView())->m_10C = ((CArcturusView*)GetView())->m_follow;
                            ((CArcturusView*)GetView())->m_follow = follow;
                        }
                        CBattleActor* member = GetWorld()->IntrudePlayer(tok[1]);
                        if (member)
                        {
                            member->FaceTo(m_game.m_centerX, m_game.m_centerZ);
                            member->m_destX = m_game.m_centerX;
                            member->m_destZ = m_game.m_centerZ;
                            member->m_pos.x = m_game.m_centerX;
                            member->m_pos.z = m_game.m_centerZ;
                            member->m_pos.y = GetWorld()->GetGroundHeight(&member->m_pos);
#if defined(ARC_RELEASE_ROTP)
                            member->m_battleOn = (int)(m_eventRunning == 0);
#else
                            member->m_battleOn = (m_eventRunning == 0);
#endif
                            ((CArcturusView*)GetView())->m_follow = (C2dActor*)member;
                        }
                    }
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9 : intrudeplayer");
            }
            else if (tok[0] == "kill")
            {
                if (tok.size() == 2)
                {
                    CBattleObject* obj = g_session.FindBattleObject(tok[1]);
                    if (obj)
                        obj->Message(0, 0x2739, 0, 0, 0);
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9 : kill");
            }
            else if (tok[0] == "lockaction")
            {
            }
            else if (tok[0] == "unlockaction")
            {
            }
            else if (tok[0] == "endbattle")
            {
                m_game.m_battleView = 6;
                g_battleTotals.m_result = 0;
                if (tok.size() == 2)
                {
                    int result = tok.GetInt(1);
                    if (result == 1)
                        result = 0;
                    else if (result == 2)
                        result = 1;
                    g_battleTotals.m_result = result;
                }
                m_headerTimer = 0;
                m_messageState = 4;
                m_messageTimer = 0;
                m_message.erase();
                CloseMessage();
            }
            else if (tok[0] == "healall")
            {
                // Never reached: the first `healall` above takes it.
                g_session.HealAll();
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
            else if (tok[0] == "stateheal")
            {
                if (tok.size() == 3)
                {
                    CBattleActor* obj = g_session.FindBattleObject(tok[1]);
                    if (obj)
                    {
                        int index = obj->m_slot;
                        int state = tok.GetInt(2);
                        // BUG-BEV-010: stateheal cleared an out-of-range bit after reporting Invalid stateId.
                        if (state > 7 || state < 0)
                        {
                            ShowError("Invalid stateId");
                        }
                        else
                        {
                            int bit = 1 << state;
                            if (obj->m_isParty)
                                g_session.SetStatus(&g_session.m_chars[g_session.m_party[index]], bit, 0);
                            else
                                g_session.SetEnemyStatus(&g_session.m_enemies[index], bit, 0);
                        }
                    }
                }
                else
                    ShowError("\xb9\xae\xb9\xfd\xbf\xc0\xb7\xf9 : stateheal");
            }
            else
            {
                ShowError("Unknown Command");
                Trace(line);
                ShowError(tok[0].c_str());
                return;
            }
        }
        line++;
    }
}

