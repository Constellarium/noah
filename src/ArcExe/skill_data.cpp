// skill_data.cpp - the skill table.
//
// diary/skill.txt is read once at start-up into an array of 0x8C-byte
// SkillTypeInfo records, which the battle and menu code then read by
// index. The file is the twin of magic_data.cpp: the same loader with
// other tags, and Exists in place of IsCooperative.
//


#include "Common.h"
#include <strstream>
#include <string.h>
#include "App.h"
#include "Tokenizer.h"
#include "DataFile.h"
#include "platform/edition.h"
#include "Skill.h"

CSkillMgr g_skillTable;

// BUG-SKILL-003: GetSkillTypeInfo returned an out-of-bounds pointer on an invalid index.
SkillTypeInfo* CSkillMgr::GetSkillTypeInfo(int index)
{
    if (index < 0 || index >= m_count)
    {
        ShowError("Error In SkillTypeInfo CSkillMgr :: GetSkillTypeInfo(int index)");
        if (m_count <= 0)
            return NULL;
        index = index < 0 ? 0 : m_count - 1;
    }
    return &m_records[index];
}

void CSkillMgr::Free()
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

// The name is compared with the first #skill group (the Korean name).
int CSkillMgr::Exists(const char* name)
{
    for (int i = 0; i < m_count; i++)
    {
        if (m_records[i].name == name)
            return 1;
    }
    return 0;
}

// The name is compared with the first #skill group (the Korean name).
int CSkillMgr::Find(const char* name)
{
    for (int i = 0; i < m_count; i++)
    {
        if (m_records[i].name == name)
            return i;
    }
    ShowError("Skill Not Found");
    ShowError(name);
    return -1;
}

#if !defined(ARC_FAMILY_2001)
// The two lists are walked in step, so line k of skill.kr pairs with
// line k of skill.jp. The search stops at the end of the shorter list.
void CSkillMgr::Translate(const char* text, std::vector<std::string>& kr,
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

// Read skill.txt. The file is read twice from memory: a first pass
// counts the "#skill" lines to size the array, the second pass fills
// the records. Each skill is a block of "#tag words..." lines:
//   #skill < Korean name > < English name >
//   #desc  words...          (looked up in skill.kr / skill.jp)
//   #cost, #power, ... one or more numbers
//   #end                     (moves on to the next record)
// The open of skill.txt is not checked. Always returns 1.
//
// Local names: VC6 /Od orders the stack slots by a hash of each local's
// name, so some names below (listOk, tz, fname, k, nameNo, which,
// suffix, bytes, tables, joined) were picked to reproduce the
// original slot order. The hidden count copy that new[] makes takes
// part in the same ordering.
int CSkillMgr::Load(const char* name)
{
    if (m_records)
    {
        ShowError("Skill Already loaded");
        delete[] m_records;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family leaves the pointer as it is after the delete[].
        m_records = 0;
#endif
    }

#if !defined(ARC_FAMILY_2001)
    // The 2001 family reads no skill.kr / skill.jp lists.
    int listOk = 1;                 // set but never read
    std::vector<std::string> tables[2];  // the skill.kr and skill.jp lines
#endif
    CTokenizer tz;
    CDataFile file;
    int cur = 0;                    // the record being filled

    file.Open(name, 0);
    int bytes = file.Size();
    char* contents = new char[bytes + 1];
    file.Read(contents, bytes);
    file.Close();
    contents[bytes] = 0;

#if !defined(ARC_FAMILY_2001)
    // The list file names: cut after the first '.' and append "kr" and "jp",
    // so diary/skill.txt gives diary/skill.kr and diary/skill.jp.
    char fname[2][256];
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
                // Cut the line at a carriage return (a '\r' in the first
                // column is kept, as in CTextRes). Empty lines are kept too,
                // so the two files stay in step line by line.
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
    int k = 1;
    int nameNo = 0;

    // Pass 1: count the skills.
    m_count = 0;
    while (counter)
    {
        tz.ReadLine(counter);
        if (tz.size())
            m_count = tz[0] == "#skill" ? m_count + 1 : m_count;
    }

    m_records = new SkillTypeInfo[m_count];

    // Pass 2: fill the records.
    // BUG-SKILL-005, BUG-SKILL-006, BUG-SKILL-007: use ReadLine in both passes,
    // check tag word counts and "< ... >" bounds, and ignore tags past m_count.
    while (src)
    {
        std::string kname;
        std::string ename;
        tz.ReadLine(src);
        if (tz.size())
        {
            if (cur >= m_count)
                continue;
            if (tz[0] == "#skill")
            {
                k = 1;
                nameNo = 0;
                while (tz.size() > k)
                {
                    if (tz[k] == "<")
                    {
                        k++;
                        while (k < (int)tz.size() && tz[k] != ">")
                        {
                            if (nameNo == 0)
                            {
                                if (kname != "")
                                    kname += " ";
                                kname += tz[k];
                            }
                            else
                            {
                                if (ename != "")
                                    ename += " ";
                                ename += tz[k];
                            }
                            k++;
                        }
                        if (k < (int)tz.size() && tz[k] == ">")
                            nameNo++;
                    }
                    k++;
                }
                m_records[cur].name = kname;
                m_records[cur].engName = ename;
            }
            else if (tz[0] == "#end")
            {
                cur++;
            }
            else if (tz[0] == "#desc")
            {
                // Join the words with single spaces, blank the last
                // space (the string keeps its length), then swap in the
                // Japanese line if skill.kr has this one.
                std::string joined("");
                for (int i = 1; i < tz.size(); i++)
#if defined(ARC_FAMILY_2001)
                    // In the 2001 family the space goes in front of each
                    // word, and the string(" ") is built in the caller
                    // before the call to operator+(string, string).
                    joined += std::string(" ") + tz[i];
#else
                    joined += tz[i] + " ";
#endif
#if defined(ARC_FAMILY_2001)
                // The 2001 family keeps the joined text as it is (it
                // starts with a space; nothing is cut and there is no lookup).
                m_records[cur].desc = joined;
#else
                bytes = joined.size();
                if (bytes > 0)
                    joined[bytes - 1] = 0;
                Translate(joined.c_str(), tables[0], tables[1]);
                m_records[cur].desc = m_text;
#endif
            }
            else if (tz[0] == "#usetype")
            {
                if (tz.size() < 2)
                    m_records[cur].useType = 0;
                else
                    m_records[cur].useType = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#cost")
            {
                m_records[cur].cost[0] = tz.size() > 1 ? atoi(tz[1].c_str()) : 0;
                m_records[cur].cost[1] = tz.size() > 2 ? atoi(tz[2].c_str()) : 0;
                m_records[cur].cost[2] = tz.size() > 3 ? atoi(tz[3].c_str()) : 0;
            }
            else if (tz[0] == "#power")
            {
                if (tz.size() >= 2)
                {
                    if (!tz[1].empty() && tz[1][0] == '+')
                        m_records[cur].powerSign = 0;
                    else
                        m_records[cur].powerSign = 1;
                    m_records[cur].power = atoi(tz[1].c_str());
                }
            }
            else if (tz[0] == "#targettype")
            {
                if (tz.size() >= 2)
                    m_records[cur].targetType = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#effect")
            {
                for (int ei = 0; ei < 6; ei++)
                    m_records[cur].effect[ei] = (int)tz.size() > ei + 1 ? atoi(tz[ei + 1].c_str()) : 0;
            }
            else if (tz[0] == "#key")
            {
                // BUG-SKILL-004: copy at most 3 characters into the 4-byte key field and NUL-terminate.
                if (tz.size() >= 2)
                {
                    strncpy(m_records[cur].key, tz[1].c_str(), 3);
                    m_records[cur].key[3] = '\0';
                }
            }
            else if (tz[0] == "#stateid")
            {
                // Eight 0/1 words, the first is bit 0.
                int bits = 0;
                for (int bi = 0; bi < 8; bi++)
                    if ((int)tz.size() > bi + 1)
                        bits += atoi(tz[bi + 1].c_str()) << bi;
                m_records[cur].stateBits = bits;
            }
            else if (tz[0] == "#restorestateid")
            {
                int bits = 0;
                for (int bi = 0; bi < 8; bi++)
                    if ((int)tz.size() > bi + 1)
                        bits += atoi(tz[bi + 1].c_str()) << bi;
                m_records[cur].restoreBits = bits;
            }
            else if (tz[0] == "#level")
            {
                if (tz.size() >= 2)
                    m_records[cur].level = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#classtype")
            {
                if (tz.size() >= 2)
                    m_records[cur].classType = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#duration")
            {
                if (tz.size() >= 2)
                    m_records[cur].range = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#splash")
            {
                if (tz.size() >= 2)
                    m_records[cur].splash = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#enlevel")
            {
                if (tz.size() >= 2)
                    m_records[cur].minLevel = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#probability")
            {
                if (tz.size() >= 2)
                    m_records[cur].probability = atoi(tz[1].c_str());
            }
            else if (tz[0] == "#attr")
            {
                if (tz.size() >= 2)
                    m_records[cur].attr = atoi(tz[1].c_str());
            }
            else
            {
                // Any other first word is shown as an error.
                ShowError(tz[0].c_str());
            }
        }
    }

    delete contents;
    contents = 0;
#if !defined(ARC_FAMILY_2001)
    tables[0].erase(tables[0].begin(), tables[0].end());
    tables[1].erase(tables[1].begin(), tables[1].end());
#endif
    return 1;
}
