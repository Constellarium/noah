// build flags (china): /Yc /Fp..\..\build\china\ArcExe\obj\rsa_res.pch
// rsa_res.cpp - CMacroRes, the cutscene script resource (.rsa, magic "GRSC").
//
// Its channels hold the timed records of the script.
//


#include "Common.h"
#include <strstream>
#include <vector>
#include "App.h"
#include "DataFile.h"
#include "platform/edition.h"
#include "MemFile.h"
// China builds this file with its own precompiled header ending here
// (see the "build flags (china)" line). Only then is
// basic_ostream::flush written before ctype::is and ios_base::good in
// ipfx's inline batch, with MacroRes.h's inlines still first. VC6 does
// not allow the pragma inside #if; the other releases compile with /Yu
// against the stand-in header, which ignores it.
#pragma hdrstop
#include "MacroRes.h"

// Delete every record, then empty the map. The channel destructor calls
// this. The loop is a while loop with the post-increment at the end.
void CMacroChannel::Clear()
{
    std::multimap<int, CMacroRecord*>::iterator iter = m_records.begin();
    while (iter != m_records.end())
    {
        delete iter->second;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        iter->second = 0;
#endif
        iter++;
    }
    m_records.erase(m_records.begin(), m_records.end());
}

// Add one record. The key is the frame number alone; the sub-step is
// stored in the record and combined with the frame (frame * 12 + step)
// only when game state 6 schedules the records.
void CMacroChannel::Add(int frame, int step, std::string text)
{
    CMacroRecord* rec = new CMacroRecord;
    rec->m_text = text;
    rec->m_step = step;
    m_records.insert(std::pair<int, CMacroRecord*>(frame, rec));
}

#if defined(ARC_RELEASE_CHINA)
// China keeps a 40-byte copy of the name that CMacroRes::Load writes
// and nothing reads. China compiles this file with its own /Yc
// precompiled header, under which VC6 orders the uninitialised .bss by
// name, so this copy sits after s_resourceCMacroRes. The name s_rsaName
// was chosen so that it sorts after s_resourceCMacroRes (s_macroName,
// s_fileName, s_lastName, s_nameBuf and s_macroPath sort before it).
static char s_rsaName[0x28];
#endif

// The one static CMacroRes that registers the prototype. The extension
// is "rsa" and the folder ".\" (the data folder itself).
IMPLEMENT_RESOURCE(CMacroRes, "rsa", ".\\")

// m_length is not set here; Load reads it.
CMacroRes::CMacroRes()
{
    m_channelCount = 0;
    m_channels = 0;
}

CMacroRes::~CMacroRes()
{
    Unload();
}

// Free the channels (and with them their records). The count is
// left as it was.
void CMacroRes::Unload()
{
    if (m_channels)
    {
        delete[] m_channels;
        m_channels = 0;
    }
    // BUG-RSA-003: Unload leaves the channel count stale.
    m_channelCount = 0;
}

int CMacroRes::GetChannelCount()
{
    return m_channelCount;
}

// Read the cutscene file `name`, then apply the optional .kr/.jp
// substitution table. The local names were chosen so that the stack
// layout matches the original.
bool CMacroRes::Load(const char* name)
{
    Unload();

#if !defined(ARC_RELEASE_ROTP)
    int length;             // size of a sidecar file
#endif
    CDataFile f;
    CMemFile memf;

    // BUG-RSA-003: no open, load or read is checked.
    if (!f.Open(name, 0))
        return false;
    if (!memf.Load(&f))
    {
        f.Close();
        return false;
    }
    f.Close();
#if defined(ARC_RELEASE_CHINA)
    // China copies the name into s_rsaName, as C3dWorldRes::Load does
    // with the script name.
    // BUG-RSA-003: the 0x28-byte copy is not bounded to the name and not terminated.
    strncpy(s_rsaName, name, 0x27);
    s_rsaName[0x27] = 0;
#endif

    char szGRSC[5] = "GRSC";
    char sig[5];
    BYTE verMajor;
    BYTE verMinor;
#if !defined(ARC_RELEASE_ROTP)
    const char* extension;
#endif
    int loop;               // the channel index
#if !defined(ARC_RELEASE_ROTP)
    char krPath[256];
    char jpName[256];
    int hasTable;
    char* textBuf;
#endif

    if (!memf.Read(sig, 4))
    {
        memf.Free();
        return false;
    }
    sig[4] = 0;
    if (strcmp(sig, szGRSC) != 0)
    {
        ShowError("CMacroRes :: Invalid Format");
        memf.Free();
        return false;
    }

    m_name = name;

    if (!memf.Read(&verMajor, 1) || !memf.Read(&verMinor, 1))
    {
        memf.Free();
        return false;
    }
    if (verMajor != 1 || verMinor > 1)
    {
        ShowError("CMacroRes :: Unsupported Version");
        memf.Free();
        return false;
    }

    if (!memf.Read(&m_channelCount, 4) || m_channelCount < 0 || !memf.Read(&m_length, 4))
    {
        m_channelCount = 0;
        memf.Free();
        return false;
    }
    m_channels = m_channelCount > 0 ? new CMacroChannel[m_channelCount] : 0;

    for (loop = 0; loop < m_channelCount; loop++)
    {
        char buf[1024];
        int count;
        int j;
        CMacroChannel* ch = &m_channels[loop];

        if (!memf.Read(buf, 0x50)) { Unload(); memf.Free(); return false; }
        // BUG-RSA-002: the name and id fields are not terminated.
        buf[0x50] = 0;
        ch->m_name = std::string(buf);
        if (!memf.Read(&ch->m_writeBack, 4) || !memf.Read(&ch->m_moveType, 4)) { Unload(); memf.Free(); return false; }
        if (!memf.Read(buf, 0x50)) { Unload(); memf.Free(); return false; }
        buf[0x50] = 0;
        ch->m_id = std::string(buf);

        if (!memf.Read(&count, 4) || count < 0) { Unload(); memf.Free(); return false; }
        for (j = 0; j < count; j++)
        {
            int frame;
            int len;
            int step;
            if (!memf.Read(&frame, 4) || !memf.Read(&step, 4) || !memf.Read(&len, 4) || len < 0)
            {
                Unload();
                memf.Free();
                return false;
            }
            // BUG-RSA-001: record text longer than 1024 bytes overflows the stack.
            // BUG-RSA-002: the record text is not terminated.
            if (len < (int)sizeof(buf))
            {
                if (len > 0 && !memf.Read(buf, len)) { Unload(); memf.Free(); return false; }
                buf[len] = 0;
                ch->Add(frame, step, std::string(buf));
            }
            else
            {
                char* dynBuf = new char[len + 1];
                if (!memf.Read(dynBuf, len))
                {
                    delete[] dynBuf;
                    Unload();
                    memf.Free();
                    return false;
                }
                dynBuf[len] = 0;
                ch->Add(frame, step, std::string(dynBuf));
                delete[] dynBuf;
            }
        }
    }
    memf.Free();

#if defined(ARC_RELEASE_ROTP) || defined(ARC_FAMILY_2001)
    // The 2001 family returns after memf.Free.
    // RotP returns true after memf.Free, without the .kr / .jp sidecar remap.
    return true;
#else
    if (noah::editionKorean())
        return true;
    // The sidecar names: cut after the first '.' and append "kr" and
    // "jp", so a.rsa gives a.kr and a.jp. A dot in a folder name is
    // found first (compare CTextRes::Load).
    strcpy(krPath, name);
    strcpy(jpName, name);
    extension = strchr(name, '.');
    if (extension)
    {
        krPath[extension - name + 1] = 0;
        jpName[extension - name + 1] = 0;
        strcat(krPath, "kr");
#if defined(ARC_RELEASE_CHINA)
        // China uses "ch".
        strcat(jpName, "ch");
#else
        strcat(jpName, noah::editionChina() ? "ch" : "jp");
#endif
    }

    // Without a .kr file the load is complete.
    hasTable = f.Open(krPath, 0);
    if (hasTable == 0)
        return true;

    std::vector<std::string> krArr;         // the .kr lines
    std::vector<std::string> transLines;    // the .jp lines

    length = f.Size();
    textBuf = new char[length + 1];
    f.Read(textBuf, length);
    f.Close();
    textBuf[length] = 0;

    std::istrstream istr(textBuf);
    while (istr)
    {
        char* p;
        char line[1000];
        istr.getline(line, 1000);

        // Cut the line at a carriage return (the same loop as in CTextRes:
        // a '\r' in the first column is kept).
        p = line;
        while (*p++)
        {
            if (*p == '\r')
                *p = 0;
        }
        // Lines of 0 or 1 characters are skipped.
        if (strlen(line) > 1)
            krArr.push_back(std::string(line));
    }
    delete[] textBuf;

    // BUG-RSA-004: the sidecar is used without checking it opened.
    if (!f.Open(jpName, 0))
        return true;
    length = f.Size();
    if (length < 0)
    {
        f.Close();
        return true;
    }
    textBuf = new char[length + 1];
    f.Read(textBuf, length);
    f.Close();
    textBuf[length] = 0;

    std::istrstream input2(textBuf);
    while (input2)
    {
        char* p;
        char line[1000];
        input2.getline(line, 1000);

        p = line;
        while (*p++)
        {
            if (*p == '\r')
                *p = 0;
        }
        if (strlen(line) > 1)
            transLines.push_back(std::string(line));
    }
    delete[] textBuf;

    // For every record, replace the first occurrence of the first .kr
    // line found in it by the .jp line with the same index.
    for (loop = 0; loop < m_channelCount; loop++)
    {
        CMacroChannel* pChannel = &m_channels[loop];
        std::multimap<int, CMacroRecord*>::iterator miter = pChannel->m_records.begin();
        while (miter != pChannel->m_records.end())
        {
            CMacroRecord* pRec = miter->second;
            std::string& text = pRec->m_text;
            int k;
            int found = 0;      // set, never used
            int pos;
            // BUG-RSA-004: the sidecar substitution indexes past the shorter line list.
            int pairCount = (int)(krArr.size() < transLines.size() ? krArr.size() : transLines.size());
            for (k = 0; k < pairCount; k++)
            {
                pos = text.find(krArr[k], 0);
                if (pos != std::string::npos)
                {
                    text.replace(pos, krArr[k].length(), transLines[k]);
                    break;
                }
            }
            ++miter;
        }
    }
    return true;
#endif
}
