// SaveList.h - the list of save slots read from Save\index.sav, and the
// Name.txt table that the save screen uses.

#ifndef ARC_SAVELIST_H
#define ARC_SAVELIST_H

#include "Common.h"
#include <list>

class CRC;

// One record of index.sav: what the save screen shows for one save.
// The play time doubles as the file name: Save\<playTime>.sav and
// Save\<playTime>.srs.
struct CSaveRecord
{
    char m_map[40];         // +0x00 map name
    char m_mapShort[20];    // +0x28 the map name again (BUG-SAVE-007)
    WORD m_party[6];        // +0x3C character id of each party slot
    WORD m_level[6];        // +0x48 level of each party member
    int  m_money;           // +0x54
    char m_partySize;       // +0x58 (3 padding bytes follow)
    int  m_playTime;        // +0x5C seconds; also the file number
    int  m_varCount;        // +0x60 number of script variables
};

// The save list. The save and load screens own one, and the game-over
// screen builds one on the stack to load a save.
class CSaveList
{
public:
    CSaveList();                        // 005C0FC0: no selection
    ~CSaveList();                       // 005C0FF0

    int  ReadIndex();                   // 005C105C: 0 if index.sav is missing
    int  WriteIndex();                  // 005C1132: 0 if it cannot be written
    // A new save goes to the front of the list; otherwise the selected
    // save is overwritten. `capture` writes the 220 x 180 thumbnail (.srs).
    void Save(CRC* capture, int isNew);
    bool Load();                        // 005C1570: load the selected save
    void Delete();                      // 005C16C7: delete the selected save
    void Select(int slot);              // 005C1800

    // Public: the save screen walks the list and sets the selection itself.
    std::list<CSaveRecord> m_list;      // +0x00
    int  m_count;                       // +0x0C number of records
    int  m_selected;                    // +0x10 -1 = no selection
};

// The Name.txt table: the first word of each line maps to the rest of
// the line.
class CNameTable
{
public:
    CNameTable();                       // 005C1816
    ~CNameTable();                      // 005C1836

    void Load();                        // 005C18A2: read Name.txt
    // The text for `key`, or `key` itself if it is not listed.
    std::string Lookup(std::string key);

protected:
    std::map<std::string, std::string> m_map;   // +0x00
};

#endif // ARC_SAVELIST_H
