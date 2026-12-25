// savecode.cpp - the save list (index.sav) and the Name.txt table.
//
// A save is three things on disk, all in the folder "Save" next to the
// data folder:
//
//   index.sav         a count, then one 100-byte CSaveRecord per save:
//                     what the save and load screens list
//   <playTime>.sav    the session itself (CSession::SaveGame/LoadGame)
//   <playTime>.srs    a 220 x 180 thumbnail of the screen
//
// The play time in seconds is the file name, so the list only has to
// remember one number per save. CSaveList keeps the records in a
// std::list in screen order (newest first) and a selected row. The
// save screen calls Select, then Save, Load or Delete, and then
// WriteIndex to store the changed list.
//
// The same screen also reads Name.txt into a CNameTable, a map from a
// word to the rest of its line, and asks it for display text.
//
// The CSaveList constructor is the first function of the
// file, not an inline: gamestate and shop_3 call this one copy, and the
// std::list<CSaveRecord> code it needs is in this file's
// template block.

#include "Common.h"
#include <stdio.h>
#include <strstream>
#include "App.h"
#include "DataFile.h"
#include "Tokenizer.h"
#include "RC.h"
#include "Session.h"
#include "SaveList.h"

// An empty string, the start value of each Name.txt entry.
static char s_empty[4];

// ---------------------------------------------------------------------
// CSaveList
// ---------------------------------------------------------------------

CSaveList::CSaveList()
{
    m_selected = -1;
    m_count = 0;
}

CSaveList::~CSaveList()
{
    m_list.erase(m_list.begin(), m_list.end());
}

int CSaveList::ReadIndex()
{
    // BUG-SAVE-015: the save path overflows its stack buffer when the folder path is long.
    char indexPath[MAX_PATH];
    sprintf(indexPath, "%s..\\Save\\index.sav", g_dataPath);
    FILE* file = fopen(indexPath, "rb");
    if (file == NULL)
        return 0;           // no saves yet

    int idx = 0;
    int numRecords;
    CSaveRecord desc;
    // BUG-SAVE-006: stop reading index.sav when fread returns short.
    if (fread(&numRecords, 4, 1, file) != 1 || numRecords < 0)
    {
        fclose(file);
        return 0;
    }
    while (idx < numRecords)
    {
        if (fread(&desc, 100, 1, file) != 1)
            break;
        m_list.push_back(desc);
        idx++;
        m_count++;
    }
    fclose(file);
    return 1;
}

int CSaveList::WriteIndex()
{
    CSaveRecord desc;
    // BUG-SAVE-015: the save path overflows its stack buffer when the folder path is long.
    char indexPath[MAX_PATH];
    sprintf(indexPath, "%s..\\Save\\index.sav", g_dataPath);
    FILE* file = fopen(indexPath, "wb");
    if (file == NULL)
    {
        // "Save file index write error"
        ShowError("\xbc\xbc\xc0\xcc\xba\xea \xc8\xad\xc0\xcf \xc0\xce\xb5\xa6"
                  "\xbd\xba \xc0\xdb\xbc\xba\xc1\xdf \xbf\xc0\xb7\xf9 \xb9\xdf\xbb\xfd");
        return 0;
    }

    fwrite(&m_count, 4, 1, file);
    std::list<CSaveRecord>::iterator node = m_list.begin();
    while (node != m_list.end())
    {
        desc = *node;
        fwrite(&desc, 100, 1, file);
        node++;
    }
    fclose(file);
    return 1;
}

void CSaveList::Save(CRC* capture, int isNew)
{
    // BUG-SAVE-015: the save path overflows its stack buffer when the folder path is long.
    char folder[MAX_PATH];
    char path[MAX_PATH];
    sprintf(folder, "%s..\\", g_dataPath);

    // Describe the save for the list.
    CSaveRecord record;
    // BUG-SAVE-007: the index.sav record copies the map name past its 20-byte field.
    memset(&record, 0, sizeof(record));
    strncpy(record.m_map, g_session.m_snapshotMap.c_str(), sizeof(record.m_map) - 1);
    strncpy(record.m_mapShort, g_session.m_snapshotMap.c_str(), sizeof(record.m_mapShort) - 1);
    record.m_partySize = g_session.m_partySize;
    for (int i = 0; i < record.m_partySize; i++)
    {
        record.m_party[i] = (WORD)g_session.m_party[i];
        g_session.m_chars[g_session.m_party[i]].UpdateLevel();
        record.m_level[i] = (WORD)g_session.m_chars[g_session.m_party[i]].m_level;
    }
    record.m_money = g_session.m_money;
    record.m_playTime = g_session.m_playTime;
    record.m_varCount = g_session.m_vars.size();

    if (isNew)
    {
        // BUG-SAVE-008: avoid filename collision when two saves share the same play-time second.
        for (;;)
        {
            bool clash = false;
            for (std::list<CSaveRecord>::iterator chk = m_list.begin(); chk != m_list.end(); chk++)
            {
                if (chk->m_playTime == record.m_playTime)
                {
                    clash = true;
                    break;
                }
            }
            if (!clash)
                break;
            record.m_playTime++;
        }
        sprintf(path, "%sSave\\%d.sav", folder, record.m_playTime);
        g_session.SaveGame(path);
        sprintf(path, "%sSave\\%d.srs", folder, record.m_playTime);
        capture->SaveThumbnail(path);
        m_list.push_front(record);
        g_session.m_lastSaveSlot = 0;
    }
    else
    {
        // Overwrite the selected save: remove its files, write new ones
        // under the new play time and replace the record.
        std::list<CSaveRecord>::iterator it = m_list.begin();
        int n = 0;
        while (it != m_list.end())
        {
            if (n == m_selected)
            {
                sprintf(path, "%sSave\\%d.sav", folder, it->m_playTime);
                remove(path);
                sprintf(path, "%sSave\\%d.srs", folder, it->m_playTime);
                remove(path);

                // BUG-SAVE-008: avoid filename collision with any other save in the list.
                for (;;)
                {
                    bool clash = false;
                    for (std::list<CSaveRecord>::iterator chk = m_list.begin(); chk != m_list.end(); chk++)
                    {
                        if (chk != it && chk->m_playTime == record.m_playTime)
                        {
                            clash = true;
                            break;
                        }
                    }
                    if (!clash)
                        break;
                    record.m_playTime++;
                }
                sprintf(path, "%sSave\\%d.sav", folder, record.m_playTime);
                g_session.SaveGame(path);
                sprintf(path, "%sSave\\%d.srs", folder, record.m_playTime);
                g_session.m_lastSaveSlot = m_selected;
                capture->SaveThumbnail(path);
                *it = record;
                m_selected = -1;
                return;
            }
            it++;
            n++;
        }

        // "Could not find the save file name in the index"
        ShowError("\xc0\xce\xb5\xa6\xbd\xba\xbf\xa1 \xbc\xbc\xc0\xcc\xba\xea\xc6\xc4"
                  "\xc0\xcf\xb8\xed\xc0\xbb \xc3\xa3\xc0\xbb \xbc\xf6 \xbe\xf8\xbe\xfa\xc0\xbd");
        Trace(m_selected);
        Trace(record.m_playTime);
        // Falls through: the count grows although no record was added.
        // Only reachable with a selection past the end of the list,
        // which the save screen does not produce.
    }
    m_count++;
}

bool CSaveList::Load()
{
    // BUG-SAVE-015: the save path overflows its stack buffer when the folder path is long.
    char folder[MAX_PATH];
    char path[MAX_PATH];
    sprintf(folder, "%s..\\", g_dataPath);
    if (m_selected == -1)
        return false;

    std::list<CSaveRecord>::iterator iter = m_list.begin();
    int i = 0;
    while (iter != m_list.end())
    {
        if (i == m_selected)
        {
            sprintf(path, "%sSave\\%d.sav", folder, iter->m_playTime);
            FILE* file = fopen(path, "rb");
            if (file == NULL)
            {
                // "This is a save file of the wrong format"
                ShowError("\xc0\xdf\xb8\xf8\xb5\xc8 \xc7\xfc\xbd\xc4\xc0\xc7 \xbc\xbc"
                          "\xc0\xcc\xba\xea \xc6\xc4\xc0\xcf\xc0\xd4\xb4\xcf\xb4\xd9");
                return false;
            }
            fclose(file);

            bool loaded = g_session.LoadGame(path);
            // BUG-SAVE-009: a failed load still changes the last save slot.
            if (!loaded)
                return false;
            g_session.m_lastSaveSlot = m_selected;
            return true;
        }
        iter++;
        i++;
    }
    // Copied from Delete: not finding the selection lowers the count.
    // Only reachable with a selection past the end of the list.
    m_count--;
    return false;
}

void CSaveList::Delete()
{
    // BUG-SAVE-015: the save path overflows its stack buffer when the folder path is long.
    char folder[MAX_PATH];
    char path[MAX_PATH];
    sprintf(folder, "%s\\..\\", g_dataPath);
    if (m_selected == -1)
        return;

    std::list<CSaveRecord>::iterator iter = m_list.begin();
    int i = 0;
    while (iter != m_list.end())
    {
        if (i == m_selected)
        {
            sprintf(path, "%sSave\\%d.sav", folder, iter->m_playTime);
            remove(path);
            sprintf(path, "%sSave\\%d.srs", folder, iter->m_playTime);
            remove(path);
            m_list.erase(iter);
            m_count--;
            return;
        }
        iter++;
        i++;
    }
}

void CSaveList::Select(int slot)
{
    m_selected = slot;
}

// ---------------------------------------------------------------------
// CNameTable
// ---------------------------------------------------------------------

CNameTable::CNameTable()
{
}

CNameTable::~CNameTable()
{
    m_map.erase(m_map.begin(), m_map.end());
}

// Name.txt has one entry per line: a key word, then the text. The text
// is stored as its words joined with spaces, so every value ends with
// one extra space.
void CNameTable::Load()
{
    char fullPath[80];
    sprintf(fullPath, "%sName.txt", g_basePath);

    CTokenizer tokens;
    CDataFile file;
    if (!file.Open(fullPath, 0))
    {
        ShowError("name.txt file \xbf\xad\xb1\xe2");   // "... open"
        return;
    }
    int fileSize = file.Size();
    char* text = new char[fileSize + 1];
    file.Read(text, fileSize);
    file.Close();
    text[fileSize] = 0;

    std::istrstream lines(text);
    while (lines)
    {
        tokens.ReadLine(lines);
        if (tokens.size())
        {
            std::string value(s_empty);
            for (int i = 1; i < tokens.size(); i++)
                value += tokens[i] + " ";
            m_map.insert(std::pair<std::string, std::string>(tokens[0], value));
        }
    }
    delete[] text;
    text = 0;
}

// A linear search, although the map could look the key up directly.
std::string CNameTable::Lookup(std::string key)
{
    std::map<std::string, std::string>::iterator it = m_map.begin();
    while (it != m_map.end())
    {
        if (it->first == key)
            return it->second;
        it++;
    }
    return key;
}
