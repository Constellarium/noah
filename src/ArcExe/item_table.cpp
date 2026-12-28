// item_table.cpp - the item table g_itemTable: the diary/item.txt
// loader, the key lookups, the upgrade levels and the two virtual
// methods of each of the fifteen ITM classes.
//
// CItemTable::Load has a compiler temporary for the new CItemRecord[]
// count; its stack slot follows the temporary's compiler name ($S39
// here), and that number counts the symbols generated before it,
// including those from the container templates in the included headers.
// Including RC.h brings the number to the one the original slot order
// needs.

#include "Common.h"
#include <strstream>
#include <string.h>
#include "App.h"
#include "Tokenizer.h"
#include "DataFile.h"
#include "platform/edition.h"
#include "Magic.h"
#include "Skill.h"
#include "Item.h"
#include "RC.h"

CItemTable g_itemTable;             // 00E2D0E8
int g_noParam = 0;                  // 00E2D134 (initialized group of .bss, after g_itemTable)

void CItemTable::Clear()
{
    if (m_items) {
        for (int i = 0; i < m_count; i++) {
            if (m_items[i]) {
                delete m_items[i];
#if !defined(ARC_FAMILY_2001)
                // The 2001 family stores no 0 after
                // any of the three deletes here.
                m_items[i] = 0;
#endif
            }
        }
        delete m_items;
#if !defined(ARC_FAMILY_2001)
        m_items = 0;
#endif
    }
    std::list<CItemLevel*>::iterator iter = m_levels.begin();
    while (iter != m_levels.end()) {
        delete *iter;
#if !defined(ARC_FAMILY_2001)
        *iter = 0;
#endif
        iter++;
    }
    m_levels.clear();
}

#if !defined(ARC_FAMILY_2001)
// The 2001 family has no Translate (see Item.h).
void CItemTable::Translate(const char* text, std::vector<std::string>& kr,
                           std::vector<std::string>& jp)
{
    std::vector<std::string>::iterator i, j;
    for (i = kr.begin(), j = jp.begin(); i != kr.end() && j != jp.end(); i++, j++) {
        if (i->compare(text) == 0) {
            m_text = *j;
            return;
        }
    }
    m_text = std::string(text);
}
#endif

// Read diary/item.txt. The structure follows the monster
// loader: a first pass counts the "#item" lines, a second pass fills one
// 0x88-byte CItemRecord per item, and a third pass builds the ITM object
// of each record's class. Each item is a block of lines:
//   #item < name > < second name > category key
//   #type, #sprname, #desc, #price, #supply, #param, #magicskillname(2)
//   #1, #2, #3              start an upgrade level block and its text page
//   any other line          diary text (looked up in item.kr / .jp)
//   #end                    store the last page and the level blocks
// #type, #price, #supply and #param inside a level block go to that
// level's CItemLevel instead of the record. The open of
// item.txt is not checked. Always returns 1.
//
// Local names: VC6 /Od orders the stack slots by a hash of each local's
// name; the names below were picked to reproduce the original order.
int CItemTable::Load(const char* name)
{
#if !defined(ARC_FAMILY_2001)
    // The 2001 family reads no item.kr / .jp lists (no kr/jp vectors, no
    // list file names, no second file open).
    int listOk = 1;                 // set but never read
    std::vector<std::string> tables[2];  // the item.kr and .jp lines
#endif
    CTokenizer tz;
    CDataFile file;
#if !defined(ARC_FAMILY_2001)
    char fname[2][256];             // the list file names
#endif
    int level;                      // the level block being read, 0 none
    int cur;                        // the record being filled
    CItemLevel* lvls[3];            // one spare CItemLevel per level block

    file.Open(name, 0);
    int bytes = file.Size();
    char* data = new char[bytes + 1];
    file.Read(data, bytes);
    file.Close();
    data[bytes] = 0;

#if !defined(ARC_FAMILY_2001)
    if (!noah::editionKorean()) {
    strcpy(fname[0], name);
    strcpy(fname[1], name);
    const char* suffix = strchr(name, '.');
    if (suffix) {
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
    for (which = 0; which < 2; which++) {
        if (file.Open(fname[which], 0)) {
            bytes = file.Size();
            char* textBuf = new char[bytes + 1];
            file.Read(textBuf, bytes);
            file.Close();
            textBuf[bytes] = 0;

            std::istrstream in(textBuf);
            tables[which].clear();
            while (in) {
                char line[1000];
                in.getline(line, 1000);
                char* p = line;
                while (*p++) {
                    if (*p == '\r')
                        *p = 0;
                }
                tables[which].push_back(std::string(line));
            }
            delete textBuf;
            textBuf = 0;
        } else {
            listOk = 0;
        }
    }
    }
#endif

    std::istrstream src(data);
    std::istrstream counter(data);
    std::string pageText;
    level = 0;
    cur = 0;
    int iItem;
    int tval;                       // the last #type value
#if defined(ARC_FAMILY_2001)
    // The 2001 family has no starting values. Both are set before their
    // first use in the name loop, so the stores would leave no bytes at
    // /O2, but they still count towards the inline allowance: with them
    // this build inlines one helper more near the end than the original
    // does. The unoptimised releases store both here.
    int k;
    int nameNo;
#else
    int k = 1;
    int nameNo = 0;
#endif
    tval = 0;
    m_levels.clear();

    // Pass 1: count the items.
    m_nameCount = 0;
    while (counter) {
        tz.ReadLine(counter);
        if (tz.size()) {
            if (tz[0] == "#item")
                m_nameCount++;
        }
    }

    Clear();
    m_items = new ITM*[m_nameCount];
    m_count = m_nameCount;
    m_records = new CItemRecord[m_nameCount];

    // One spare CItemLevel per level block; #end keeps the used ones.
    for (iItem = 0; iItem < 3; iItem++) {
        lvls[iItem] = new CItemLevel;
        lvls[iItem]->Reset();
    }

    // Pass 2: fill the records.
    pageText = "";
    int itemOpen = 0;                  // inside #item ... #end
    while (src) {
        char text[2048];
        src.getline(text, 2048);
        tz.Split(std::string(text));
        if (tz.size()) {
        // BUG-ITEM-007: ignore tags past the last #end and bound word scans.
        if (cur >= m_nameCount)
            continue;
        if (tz[0] == "#item") {
            m_names[cur].name = "";
            m_names[cur].name2 = "";
            m_names[cur].category = 0;
            m_names[cur].key = "";
            k = 1;
            nameNo = 0;
            while (tz.size() > k) {
                // After the second group: the category and the key.
                if (nameNo > 1) {
                    m_names[cur].category = atoi(tz[k].c_str());
                    k++;
                    if (k < (int)tz.size())
                        m_names[cur].key += tz[k];
                }
                if (k < (int)tz.size() && tz[k] == "<") {
                    k++;
                    while (k < (int)tz.size() && tz[k] != ">") {
                        if (nameNo == 0) {
                            if (m_names[cur].name != "")
                                m_names[cur].name += " ";
                            m_names[cur].name += tz[k];
                        } else {
                            if (m_names[cur].name2 != "")
                                m_names[cur].name2 += " ";
                            m_names[cur].name2 += tz[k];
                        }
                        k++;
                    }
                    if (k < (int)tz.size() && tz[k] == ">")
                        nameNo++;
                }
                k++;
            }
            m_records[cur].key = m_names[cur].key;
#if !defined(ARC_FAMILY_2001)
            // The 2001 family has no display name (the record has no name string).
            Translate(m_names[cur].name.c_str(), tables[0], tables[1]);
            m_records[cur].name = m_text;
#endif
            m_records[cur].supply = 0;
            if (itemOpen) {
                ShowError("Syntax Error In Item.txt");
                ShowError(m_records[cur].key.c_str());
            }
            itemOpen = 1;
        } else if (tz[0] == "#end") {
            m_texts[cur].insert(std::pair<int, std::string>(level, std::string(pageText)));
            pageText = "";
            for (int lv = 0; lv < 3; lv++) {
                int used = lvls[lv]->HasOverride();
                if (used) {
                    lvls[lv]->m_item = cur;
                    lvls[lv]->m_level = lv + 1;
                    m_levels.push_back(lvls[lv]);
                    lvls[lv] = new CItemLevel;
                    lvls[lv]->Reset();
                }
            }
            if (!itemOpen) {
                ShowError("Syntax Error In Item.txt");
                ShowError(m_records[cur].key.c_str());
            }
            itemOpen = 0;
            level = 0;
            cur++;
#if defined(ARC_RELEASE_CHINA)
            // China tests records 159 and 160 and assigns them to
            // themselves. It has no other effect.
            if (cur == 159)
                cur = cur;
            else if (cur == 160)
                cur = cur;
#endif
        } else if (tz[0] == "#1" || tz[0] == "#2" || tz[0] == "#3") {
            // As in the monster loader, "#1" does not store the page
            // before it.
            if (tz[0] != "#1") {
                m_texts[cur].insert(std::pair<int, std::string>(level, std::string(pageText)));
                pageText = "";
            }
            level = atoi(&tz[0][1]);
        } else if (tz[0] == "#type") {
            tval = tz.size() < 2 ? 14 : atoi(tz[1].c_str());
            if (level == 0) {
                if (tz.size() < 2)
                    m_records[cur].type = 14;
                else
                    m_records[cur].type = atoi(tz[1].c_str());
            } else {
                if (tz.size() < 2)
                    lvls[level - 1]->m_type = -1;
                else
                    lvls[level - 1]->m_type = atoi(tz[1].c_str());
            }
        } else if (tz[0] == "#sprname") {
            if (tz.size() < 2)
                m_records[cur].sprName = "null2.ico";
            else
                m_records[cur].sprName = tz[1];
        } else if (tz[0] == "#desc") {
            if (tz.size() < 2) {
                m_records[cur].desc = "";
            } else {
#if defined(ARC_FAMILY_2001)
                m_records[cur].desc = tz[1];
#else
                Translate(tz[1].c_str(), tables[0], tables[1]);
                m_records[cur].desc = m_text;
#endif
            }
        } else if (tz[0] == "#price") {
            if (level == 0) {
                if (tz.size() < 2)
                    m_records[cur].price = 0;
                else
                    m_records[cur].price = atoi(tz[1].c_str());
            } else {
                if (tz.size() < 2)
                    lvls[level - 1]->m_price = -1;
                else
                    lvls[level - 1]->m_price = atoi(tz[1].c_str());
            }
        } else if (tz[0] == "#supply") {
            if (level == 0) {
                if (tz.size() < 2)
                    m_records[cur].supply = 0;
                else
                    m_records[cur].supply = atoi(tz[1].c_str());
            } else {
                if (tz.size() < 2)
                    lvls[level - 1]->m_supplyVolume = -1;
                else
                    lvls[level - 1]->m_supplyVolume = atoi(tz[1].c_str());
            }
        } else if (tz[0] == "#param") {
            if (level == 0) {
                // Value 9 of a weapon is a decimal, stored times 100.
                if (tval == 0) {
                for (int x = 0; x < 11; x++) {
                    if (x == 9) {
                        if (tz.size() <= x + 1)
                            m_records[cur].params[x] = 0;
                        else
                            m_records[cur].params[x] = (int)(atof(tz[x + 1].c_str()) * 100.0);
                    } else {
                        if (tz.size() <= x + 1)
                            m_records[cur].params[x] = 0;
                        else
                            m_records[cur].params[x] = atoi(tz[x + 1].c_str());
                    }
                }
                } else {
                for (int y = 0; y < 11; y++) {
                    if (tz.size() <= y + 1)
                        m_records[cur].params[y] = 0;
                    else
                        m_records[cur].params[y] = atoi(tz[y + 1].c_str());
                }
                }
            } else {
                // A leftover developer warning; the values are still
                // stored.
                ShowError(m_records[cur].key.c_str());
                ShowError("#param level != 0");
            for (int pos = 0; pos < 11; pos++) {
                if (tz.size() <= pos + 1)
                    lvls[level - 1]->m_params[pos] = -1;
                else
                    lvls[level - 1]->m_params[pos] = atoi(tz[pos + 1].c_str());
            }
            }
        } else if (tz[0] == "#magicskillname") {
            // BUG-ITEM-007: check word count before reading tz[1].
            if (tz.size() >= 2) {
                if (tz[1] == "\xbe\xf8\xc0\xbd") {
                    // "none": no linked skill or spell.
                } else if (g_skillTable.Exists(tz[1].c_str())) {
                    m_records[cur].linkKind = 0;
                    m_records[cur].link1 = g_skillTable.Find(tz[1].c_str());
                } else {
                    m_records[cur].linkKind = 1;
                    m_records[cur].link1 = g_magicTable.Find(tz[1].c_str());
                }
            }
        } else if (tz[0] == "#magicskillname2") {
            // Bug: linkKind is shared by both links.
            if (tz.size() >= 2) {
                if (tz[1] == "\xbe\xf8\xc0\xbd") {
                    // "none": no linked skill or spell.
                } else if (g_skillTable.Exists(tz[1].c_str())) {
                    m_records[cur].linkKind = 0;
                    m_records[cur].link2 = g_skillTable.Find(tz[1].c_str());
                } else {
                    m_records[cur].linkKind = 1;
                    m_records[cur].link2 = g_magicTable.Find(tz[1].c_str());
                }
            }
        } else {
            // An unknown tag shows the line's first word.
            if (tz[0][0] == '#')
                ShowError(tz[0].c_str());
            // BUG-ITEM-007: only strip a trailing '\r' so LF-only diary lines keep their last character.
#if defined(ARC_FAMILY_2001)
            std::string raw(text);
            if (!raw.empty() && raw[raw.length() - 1] == '\r')
                raw.erase(raw.length() - 1, 1);
            pageText = pageText + raw + " ";
#else
            bytes = strlen(text);
            if (bytes > 0 && text[bytes - 1] == '\r')
                text[bytes - 1] = 0;
            Translate(text, tables[0], tables[1]);
            pageText = pageText + m_text;
            pageText += " ";
#endif
        }
        }
    }

    m_nameCount = cur;
    for (iItem = 0; iItem < 3; iItem++) {
        delete lvls[iItem];
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        lvls[iItem] = 0;
#endif
    }
    delete data;
    data = 0;
#if !defined(ARC_FAMILY_2001)
    tables[0].erase(tables[0].begin(), tables[0].end());
    tables[1].erase(tables[1].begin(), tables[1].end());
#endif

    // Pass 3: one object of the record's class per item. A type above
    // 14 creates no object, and the copies below then write through an
    // unset pointer.
    for (iItem = 0; iItem < m_nameCount; iItem++) {
        switch (m_records[iItem].type) {
        case 0:
            m_items[iItem] = new ITMWeapon;
            ((ITMWeapon*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMWeapon*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMWeapon*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMWeapon*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMWeapon*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMWeapon*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMWeapon*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMWeapon*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            ((ITMWeapon*)m_items[iItem])->m_p8 = m_records[iItem].params[8];
            ((ITMWeapon*)m_items[iItem])->m_p9 = m_records[iItem].params[9];
            ((ITMWeapon*)m_items[iItem])->m_p10 = m_records[iItem].params[10];
            break;
        case 1:
            m_items[iItem] = new ITMShield;
            ((ITMShield*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMShield*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMShield*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMShield*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMShield*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMShield*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMShield*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMShield*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            ((ITMShield*)m_items[iItem])->m_p8 = m_records[iItem].params[8];
            break;
        case 2:
            m_items[iItem] = new ITMArmor;
            ((ITMArmor*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMArmor*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMArmor*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMArmor*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMArmor*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMArmor*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMArmor*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMArmor*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            break;
        case 3:
            m_items[iItem] = new ITMHelmet;
            ((ITMHelmet*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMHelmet*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMHelmet*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMHelmet*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMHelmet*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMHelmet*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMHelmet*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMHelmet*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            break;
        case 4:
            m_items[iItem] = new ITMShoes;
            ((ITMShoes*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMShoes*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMShoes*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMShoes*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMShoes*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMShoes*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMShoes*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMShoes*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            break;
        case 5:
            m_items[iItem] = new ITMAcc1;
            ((ITMAcc1*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMAcc1*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMAcc1*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMAcc1*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMAcc1*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMAcc1*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMAcc1*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMAcc1*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            break;
        case 6:
            m_items[iItem] = new ITMAcc2;
            ((ITMAcc2*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMAcc2*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMAcc2*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMAcc2*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMAcc2*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMAcc2*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMAcc2*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMAcc2*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            break;
        case 7:
            m_items[iItem] = new ITMFood;
            ((ITMFood*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMFood*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMFood*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMFood*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMFood*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMFood*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMFood*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            ((ITMFood*)m_items[iItem])->m_p7 = m_records[iItem].params[7];
            ((ITMFood*)m_items[iItem])->m_p8 = m_records[iItem].params[8];
            break;
        case 8:
            m_items[iItem] = new ITMRestore;
            ((ITMRestore*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMRestore*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMRestore*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMRestore*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMRestore*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            break;
        case 9:
            m_items[iItem] = new ITMGrenade;
            ((ITMGrenade*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMGrenade*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMGrenade*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMGrenade*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            break;
        case 10:
            m_items[iItem] = new ITMUpitem;
            ((ITMUpitem*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMUpitem*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMUpitem*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMUpitem*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMUpitem*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMUpitem*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            break;
        case 11:
            m_items[iItem] = new ITMUpitem2;
            ((ITMUpitem2*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMUpitem2*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMUpitem2*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMUpitem2*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMUpitem2*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMUpitem2*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            ((ITMUpitem2*)m_items[iItem])->m_p6 = m_records[iItem].params[6];
            break;
        case 12:
            m_items[iItem] = new ITMDownitem;
            ((ITMDownitem*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            ((ITMDownitem*)m_items[iItem])->m_p1 = m_records[iItem].params[1];
            ((ITMDownitem*)m_items[iItem])->m_p2 = m_records[iItem].params[2];
            ((ITMDownitem*)m_items[iItem])->m_p3 = m_records[iItem].params[3];
            ((ITMDownitem*)m_items[iItem])->m_p4 = m_records[iItem].params[4];
            ((ITMDownitem*)m_items[iItem])->m_p5 = m_records[iItem].params[5];
            break;
        case 13:
            m_items[iItem] = new ITMSystem;
            ((ITMSystem*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            break;
        case 14:
            m_items[iItem] = new ITMEvent;
            ((ITMEvent*)m_items[iItem])->m_p0 = m_records[iItem].params[0];
            break;
        // BUG-ITEM-005: an item type outside 0-14 left m_items[iItem] uninitialized.
        default:
            ShowError(m_records[iItem].key.c_str());
            m_items[iItem] = new ITMEvent;
            break;
        }
        m_items[iItem]->m_key = m_records[iItem].key;
#if !defined(ARC_FAMILY_2001)
        m_items[iItem]->m_name = m_records[iItem].name;
#endif
        m_items[iItem]->m_description = m_records[iItem].desc;
        m_items[iItem]->m_sprite = m_records[iItem].sprName;
        m_items[iItem]->m_price = m_records[iItem].price;
        m_items[iItem]->m_supplyVolume = m_records[iItem].supply;
        m_items[iItem]->m_type = m_records[iItem].type;
        m_items[iItem]->m_linkKind = m_records[iItem].linkKind;
        m_items[iItem]->m_link1 = m_records[iItem].link1;
        m_items[iItem]->m_link2 = m_records[iItem].link2;
    }
    delete[] m_records;
    m_records = 0;
    m_count = m_nameCount;
    return 1;
}

int CItemTable::FindNameKey(std::string key)
{
    std::map<int, CItemName>::iterator iter = m_names.begin();
    while (iter != m_names.end()) {
        int id = iter->first;
        CItemName& name = iter->second;
        if (name.key == key)
            return id;
        iter++;
    }
    return -1;
}

int CItemTable::FindKey(const char* key)
{
    for (int i = 0; i < m_count; i++) {
        if (m_items[i]->m_key == key)
            return i;
    }
    ShowError("Item Not Found");
    ShowError(key);
    return -1;
}

void CItemTable::ApplyLevel(int item, int level)
{
    for (int lv = 1; lv <= level; lv++) {
        std::list<CItemLevel*>::iterator it = m_levels.begin();
        while (it != m_levels.end()) {
            if ((*it)->m_item == item && (*it)->m_level == lv) {
                for (int n = 0; n < 11; n++)
                    m_items[item]->Param(n) = (*it)->m_params[n] != -1
                        ? (*it)->m_params[n] : m_items[item]->Param(n);
                m_items[item]->m_type = (*it)->m_type != -1
                    ? (*it)->m_type : m_items[item]->m_type;
                m_items[item]->m_price = (*it)->m_price != -1
                    ? (*it)->m_price : m_items[item]->m_price;
                m_items[item]->m_supplyVolume = (*it)->m_supplyVolume != -1
                    ? (*it)->m_supplyVolume : m_items[item]->m_supplyVolume;
                return;
            }
            it++;
        }
    }
}

int CItemTable::IsWeaponKind(int item)
{
    if (m_items[item]->m_type == 0) {
        switch (m_items[item]->Get(7)) {
        case 2:
        case 3:
        case 7:
        case 8:
        case 9:
        case 11:
        case 12:
        case 13:
            return 1;
        }
    }
    return 0;
}

int CItemTable::IsAcc2Kind(int item)
{
    if (m_items[item]->m_type == 6) {
        switch (m_items[item]->Get(7)) {
        case 1:
        case 4:
        case 5:
            return 1;
        }
    }
    return 0;
}

void CItemLevel::Reset()
{
    m_item = -1;
    m_level = 0;
    m_type = -1;
    m_price = -1;
    m_supplyVolume = -1;
    // BUG-ITEM-004: the eleventh parameter is never reset.
    for (int i = 0; i < 11; i++)
        m_params[i] = -1;
}

// Like Reset, it looks at ten parameters only.
int CItemLevel::HasOverride()
{
    int r = 0;
    // BUG-ITEM-004: the eleventh override is never checked.
    for (int i = 0; i < 11; i++) {
        r = m_params[i] != -1;
        if (r)
            return r;
    }
    if (m_type != -1)
        r = 1;
    else if (m_price != -1)
        r = 1;
    else if (m_supplyVolume != -1)
        r = 1;
    return r;
}

int& ITMWeapon::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    case 8:
        return m_p8;
    case 9:
        return m_p9;
    case 10:
        return m_p10;
    }
    return g_noParam;
}

int ITMWeapon::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    case 9:
        return m_p8;
    case 24:
        return m_p9;
    case 17:
        return m_p10;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMShield::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    case 8:
        return m_p8;
    }
    return g_noParam;
}

int ITMShield::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    case 9:
        return m_p8;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMArmor::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    }
    return g_noParam;
}

int ITMArmor::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMHelmet::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    }
    return g_noParam;
}

int ITMHelmet::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMShoes::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    }
    return g_noParam;
}

int ITMShoes::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 3:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMAcc1::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    }
    return g_noParam;
}

int ITMAcc1::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMAcc2::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    }
    return g_noParam;
}

int ITMAcc2::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 4:
        return m_p3;
    case 5:
        return m_p4;
    case 6:
        return m_p5;
    case 7:
        return m_p6;
    case 26:
        return m_p7;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMRestore::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    }
    return g_noParam;
}

int ITMRestore::Get(int stat)
{
    switch (stat) {
    case 17:
        return m_p1;
    case 16:
        return m_p0;
    case 13:
        return m_p2;
    case 14:
        return m_p3;
    case 15:
        return m_p4;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMGrenade::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    }
    return g_noParam;
}

int ITMGrenade::Get(int stat)
{
    switch (stat) {
    case 16:
        return m_p0;
    case 18:
        return m_p1;
    case 17:
        return m_p2;
    case 9:
        return m_p3;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMUpitem::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    }
    return g_noParam;
}

int ITMUpitem::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 19:
        return m_p4;
    case 1:
        return m_p1;
    case 4:
        return m_p2;
    case 16:
        return m_p5;
    case 3:
        return m_p3;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMUpitem2::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    }
    return g_noParam;
}

int ITMUpitem2::Get(int stat)
{
    switch (stat) {
    case 22:
        return m_p3;
    case 21:
        return m_p2;
    case 5:
        return m_p4;
    case 23:
        return m_p0;
    case 20:
        return m_p1;
    case 16:
        return m_p5;
    case 17:
        return m_p6;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMFood::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    case 6:
        return m_p6;
    case 7:
        return m_p7;
    case 8:
        return m_p8;
    }
    return g_noParam;
}

int ITMFood::Get(int stat)
{
    switch (stat) {
    case 6:
        return m_p0;
    case 10:
        return m_p1;
    case 11:
        return m_p2;
    case 12:
        return m_p3;
    case 16:
        return m_p7;
    case 13:
        return m_p4;
    case 14:
        return m_p5;
    case 15:
        return m_p6;
    case 25:
        return m_p8;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMDownitem::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    case 1:
        return m_p1;
    case 2:
        return m_p2;
    case 3:
        return m_p3;
    case 4:
        return m_p4;
    case 5:
        return m_p5;
    }
    return g_noParam;
}

int ITMDownitem::Get(int stat)
{
    switch (stat) {
    case 0:
        return m_p0;
    case 19:
        return m_p4;
    case 1:
        return m_p1;
    case 4:
        return m_p2;
    case 16:
        return m_p5;
    case 3:
        return m_p3;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMSystem::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    }
    return g_noParam;
}

int ITMSystem::Get(int stat)
{
    switch (stat) {
    case 8:
        return m_p0;
    }
    ShowError("Fuck you");
    return -1;
}

int& ITMEvent::Param(int i)
{
    switch (i) {
    case 0:
        return m_p0;
    }
    return g_noParam;
}

int ITMEvent::Get(int stat)
{
    switch (stat) {
    case 27:
        return m_p0;
    }
    ShowError("Fuck you");
    return -1;
}
