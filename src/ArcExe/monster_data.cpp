// monster_data.cpp - the monster table.
//
// diary/monster.txt is read once at start-up into an array of 0xDC-byte
// MonsterTypeInfo records. Next to the records the loader fills two maps:
// the diary names (m_names) and the diary text pages (m_pages).
//


#include "Common.h"
#include <strstream>
#include <string.h>
#include "App.h"
#include "Tokenizer.h"
#include "DataFile.h"
#include "platform/edition.h"
#include "Magic.h"
#include "Skill.h"
#include "Monster.h"

CMonsterMgr g_monsterTable;

void CMonsterMgr::Free()
{
    if (m_records)
    {
        delete[] m_records;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family leaves the pointer as it is after the delete[].
        m_records = 0;
#endif
    }
}

// BUG-MONSTER-001: GetMonsterTypeInfo copied an out-of-bounds record on an invalid index.
MonsterTypeInfo CMonsterMgr::GetMonsterTypeInfo(int index)
{
    if (index < 0 || index >= m_size)
    {
        ShowError("Error In MonsterTypeInfo CMonsterMgr :: GetMonsterTypeInfo(int index)");
        return MonsterTypeInfo();
    }
    return m_records[index];
}

// The name is compared with the first #monster group.
int CMonsterMgr::Find(const char* name)
{
    for (int i = 0; i < m_size; i++)
    {
        if (m_records[i].name == name)
            return i;
    }
    ShowError("Monster Not Found");
    ShowError(name);
    return -1;
}

#if !defined(ARC_FAMILY_2001)
// The same lookup as CMagicTable::Translate.
void CMonsterMgr::Translate(const char* text, std::vector<std::string>& kr,
                            std::vector<std::string>& jp)
{
    std::vector<std::string>::iterator korean = kr.begin();
    std::vector<std::string>::iterator japanese = jp.begin();
    for (; korean != kr.end() && japanese != jp.end(); korean++, japanese++)
    {
        if (korean->compare(text) == 0)
        {
            m_text = *japanese;
            return;
        }
    }
    m_text = std::string(text);
}
#endif

// Read monster.txt. As in the magic loader, a first pass counts the
// "#monster" lines to size the array and a second pass fills it. Each
// monster is a block of lines:
//   #monster < name > < second name > category key
//   #desc, #level, #hp, ... one or more words
//   #1, #2, #3              start a diary text page
//   any other line          diary text (looked up in monster.kr / .jp)
//   #end                    store the last page, next record
// The open of monster.txt is not checked. Always returns 1.
//
// Local names: VC6 /Od orders the stack slots by a hash of each local's
// name; the names below were picked to reproduce the original order.
int CMonsterMgr::Load(const char* name)
{
#if !defined(ARC_FAMILY_2001)
    // The 2001 family reads no monster.kr / .jp lists.
    int listOk = 1;                 // set but never read
    std::vector<std::string> tables[2];  // the monster.kr and .jp lines
#endif
    CTokenizer tz;
    CDataFile file;
#if !defined(ARC_FAMILY_2001)
    char fname[2][256];             // the list file names
#endif
    int level = 0;                  // the page being collected
    int cur = 0;                    // the record being filled

    file.Open(name, 0);
    int bytes = file.Size();
    char* contents = new char[bytes + 1];
    file.Read(contents, bytes);
    file.Close();
    contents[bytes] = 0;

#if !defined(ARC_FAMILY_2001)
    // The list file names, as in the magic loader: cut after the first
    // '.' and append "kr" and "jp".
    if (!noah::editionKorean()) {
    strcpy(fname[0], name);
    strcpy(fname[1], name);
    const char* suffix = strchr(name, '.');
    if (suffix)
    {
        fname[0][suffix - name + 1] = 0;
        fname[1][suffix - name + 1] = 0;
        strcat(fname[0], "kr");
#if defined(ARC_RELEASE_CHINA)
        // China uses "ch".
        strcat(fname[1], "ch");
#else
        strcat(fname[1], noah::editionChina() ? "ch" : "jp");
    }
#endif

    int which;
    for (which = 0; which < 2; which++)
    {
        if (file.Open(fname[which], 0))
        {
            bytes = file.Size();
            char* textBuf = new char[bytes + 1];
            file.Read(textBuf, bytes);
            file.Close();
            textBuf[bytes] = 0;

            std::istrstream in(textBuf);
            tables[which].clear();
            while (in)
            {
                char line[1000];
                in.getline(line, 1000);
                char* p = line;
                while (*p++)
                {
                    if (*p == '\r')
                        *p = 0;
                }
                tables[which].push_back(std::string(line));
            }
            delete textBuf;
            textBuf = 0;
        }
        else
        {
            listOk = 0;
        }
    }
    }
#endif

    std::istrstream src(contents);
    std::istrstream counter(contents);
    std::string pageText;
#if defined(ARC_FAMILY_2001)
    // The 2001 family has no starting values here. Both are set before
    // their first use in the name loop, so the stores would leave no
    // bytes at /O2, but they still count towards the inline allowance:
    // with them this build inlines one helper more near the end than
    // retail does. The /Od releases store both here.
    int k;
    int nameNo;
#else
    int k = 1;
    int nameNo = 0;
#endif

    // Pass 1: count the monsters.
    m_count = 0;
    while (counter)
    {
        tz.ReadLine(counter);
        if (tz.size())
            m_count = tz[0] == "#monster" ? m_count + 1 : m_count;
    }

    // Bug: tags after the last #end write the record past
    // the end of this array.
    m_size = m_count;
    m_records = new MonsterTypeInfo[m_count];

    // Pass 2: fill the records.
    // BUG-MONSTER-003, BUG-MONSTER-004, BUG-MONSTER-005: match pass-1 1024-byte line buffer, bound word scans, and ignore tags past m_size.
    pageText = "";
    while (src)
    {
        char text[1024];
        src.getline(text, 1024);
        tz.Split(std::string(text));
        if (tz.size())
        {
            if (cur >= m_size)
                continue;
            if (tz[0] == "#monster")
            {
                m_names[cur].name = "";
                m_names[cur].name2 = "";
                m_names[cur].category = 0;
                m_names[cur].key = "";
                k = 1;
                nameNo = 0;
                while (tz.size() > k)
                {
                    // After the second group: the category and the key.
                    if (nameNo > 1)
                    {
                        m_names[cur].category = atoi(tz[k].c_str());
                        k++;
                        if (k < tz.size())
                            m_names[cur].key += tz[k];
                    }
                    if (k < tz.size() && tz[k] == "<")
                    {
                        k++;
                        while (k < tz.size() && tz[k] != ">")
                        {
                            if (nameNo == 0)
                            {
                                if (m_names[cur].name != "")
                                    m_names[cur].name += " ";
                                m_names[cur].name += tz[k];
                            }
                            else
                            {
                                if (m_names[cur].name2 != "")
                                    m_names[cur].name2 += " ";
                                m_names[cur].name2 += tz[k];
                            }
                            k++;
                        }
                        if (k < tz.size() && tz[k] == ">")
                            nameNo++;
                    }
                    k++;
                }
                m_records[cur].name = m_names[cur].name.c_str();
                m_records[cur].captionZoom = 1.0f;
                m_records[cur].apCaptionZoom = 1.0f;
                m_records[cur].tactics[0] = 0;
                m_records[cur].tactics[1] = 1;
                m_records[cur].tactics[2] = 2;
                m_records[cur].tactics[3] = 3;
                m_records[cur].ability[0] = -1;
                m_records[cur].ability[1] = -1;
                m_records[cur].ability[2] = -1;
                m_records[cur].ability[3] = -1;
                m_records[cur].ability[4] = -1;
                m_records[cur].stunEffectDeltaY = 0;
                m_records[cur].shadowZoom = 1.0f;
                m_records[cur].radius = 0;
            }
            else if (tz[0] == "#end")
            {
                m_pages[cur].insert(std::pair<int, std::string>(level, std::string(pageText)));
                pageText = "";
                level = 0;
                cur++;
            }
            else if (tz[0] == "#1" || tz[0] == "#2" || tz[0] == "#3")
            {
                // "#2" and "#3" store the page before them; "#1" does
                // not, so text before it becomes the start of page 1.
                if (tz[0] != "#1")
                {
                    m_pages[cur].insert(std::pair<int, std::string>(level, std::string(pageText)));
                    pageText = "";
                }
                level = atoi(&tz[0][1]);
            }
            else if (tz[0] == "#desc")
            {
                if (tz.size() < 2)
                    m_records[cur].desc = ' ';    // operator=(char), 005AB670
                else
                    m_records[cur].desc = tz[1].c_str();
            }
            else if (tz[0] == "#level")
            {
                if (tz.size() < 2)
                    m_records[cur].level = 1;
                else
                    m_records[cur].level = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#is3d")
            {
                if (tz.size() < 2)
                    m_records[cur].is3d = 0;
                else
                    m_records[cur].is3d = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#rmaname")
            {
                m_records[cur].rmaName = tz[1].c_str();
            }
            else if (tz[0] == "#type")
            {
                if (tz.size() < 2)
                {
                    m_records[cur].type = 0;
                }
                else
                {
                    m_records[cur].type = atoi(tz[1].c_str());
                    m_names[cur].category = m_records[cur].type;
                }
            }
            else if (tz[0] == "#sprname")
            {
                m_records[cur].sprName = tz[1].c_str();
            }
            else if (tz[0] == "#actname")
            {
                m_records[cur].actName = tz[1].c_str();
            }
            else if (tz[0] == "#hp")
            {
                m_records[cur].hp = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#shp")
            {
                m_records[cur].shp = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#attr")
            {
                m_records[cur].attr = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#stateId")
            {
                m_records[cur].stateId = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#phyAtk")
            {
                m_records[cur].phyAtk = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#phyDef")
            {
                m_records[cur].phyDef = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#magDef")
            {
                m_records[cur].magDef = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#spd")
            {
                m_records[cur].spd = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#luck")
            {
                m_records[cur].luck = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#duration")
            {
                m_records[cur].range = (int)(atof(tz[1].c_str()) * 100.0);
            }
            else if (tz[0] == "#magDefRate")
            {
                m_records[cur].magDefRate = atoi(tz[1].c_str());
            }
            // #ability1..5: a skill name first, then a spell name.
            else if (tz[0] == "#ability1")
            {
                if (g_skillTable.Exists(tz[1].c_str()))
                {
                    m_records[cur].ability[0] = g_skillTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[0] = 0;
                }
                else
                {
                    m_records[cur].ability[0] = g_magicTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[0] = 1;
                }
            }
            else if (tz[0] == "#ability2")
            {
                if (g_skillTable.Exists(tz[1].c_str()))
                {
                    m_records[cur].ability[1] = g_skillTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[1] = 0;
                }
                else
                {
                    m_records[cur].ability[1] = g_magicTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[1] = 1;
                }
            }
            else if (tz[0] == "#ability3")
            {
                if (g_skillTable.Exists(tz[1].c_str()))
                {
                    m_records[cur].ability[2] = g_skillTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[2] = 0;
                }
                else
                {
                    m_records[cur].ability[2] = g_magicTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[2] = 1;
                }
            }
            else if (tz[0] == "#ability4")
            {
                if (g_skillTable.Exists(tz[1].c_str()))
                {
                    m_records[cur].ability[3] = g_skillTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[3] = 0;
                }
                else
                {
                    m_records[cur].ability[3] = g_magicTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[3] = 1;
                }
            }
            else if (tz[0] == "#ability5")
            {
                if (g_skillTable.Exists(tz[1].c_str()))
                {
                    m_records[cur].ability[4] = g_skillTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[4] = 0;
                }
                else
                {
                    m_records[cur].ability[4] = g_magicTable.Find(tz[1].c_str());
                    m_records[cur].isMagic[4] = 1;
                }
            }
            else if (tz[0] == "#expGain")
            {
                m_records[cur].expGain = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#goldGain")
            {
                m_records[cur].goldGain = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#tactics")
            {
                m_records[cur].tactics[0] = atoi(tz[1].c_str());
                m_records[cur].tactics[1] = atoi(tz[2].c_str());
                m_records[cur].tactics[2] = atoi(tz[3].c_str());
                m_records[cur].tactics[3] = atoi(tz[4].c_str());
            }
            else if (tz[0] == "#captionZoom")
            {
                m_records[cur].captionZoom = (float)atof(tz[1].c_str());
            }
            else if (tz[0] == "#apCaptionZoom")
            {
                m_records[cur].apCaptionZoom = (float)atof(tz[1].c_str());
            }
            else if (tz[0] == "#stunEffectDeltaY")
            {
                m_records[cur].stunEffectDeltaY = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#shadowZoom")
            {
                m_records[cur].shadowZoom = (float)atof(tz[1].c_str());
            }
            else if (tz[0] == "#radius")
            {
                m_records[cur].radius = (float)atof(tz[1].c_str());
            }
            else
            {
                // A diary text line. The raw line is used, not the
                // words. Its last character, the '\r' of a CR LF file, is
                // cut, then a space is added after the (translated) line.
                // BUG-MONSTER-002: strip trailing '\r' only when present so LF files do not lose their last character.
#if defined(ARC_FAMILY_2001)
                bytes = strlen(text);
                if (bytes > 0 && text[bytes - 1] == '\r')
                    text[bytes - 1] = 0;
                pageText = pageText + std::string(text) + " ";
#else
                bytes = strlen(text);
                if (bytes > 0 && text[bytes - 1] == '\r')
                    text[bytes - 1] = 0;
                Translate(text, tables[0], tables[1]);
                pageText = pageText + m_text + " ";
#endif
            }
        }
    }

    m_count = cur;
    delete contents;
    contents = 0;
#if !defined(ARC_FAMILY_2001)
    tables[0].erase(tables[0].begin(), tables[0].end());
    tables[1].erase(tables[1].begin(), tables[1].end());
#endif
    return 1;
}

// Used by the battle set-up and the script interpreter.
int CMonsterMgr::FindName(std::string name)
{
    std::map<int, CMonsterName>::iterator it = m_names.begin();
    while (it != m_names.end())
    {
        int id = it->first;
        std::string& entry = it->second.name;
        if (entry == name)
            return id;
        it++;
    }
    return -1;
}
