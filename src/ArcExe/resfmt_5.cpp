// build flags (rotp): /Yc /Fp..\..\build\rotp\ArcExe\obj\resfmt_5.pch
// resfmt_5.cpp - CTextRes, the text resource (.scr map scripts, shop.txt, library.txt).
//

#include "Common.h"
#include <strstream>
#include "App.h"
#include "DataFile.h"
#include "platform/edition.h"
// RotP builds this file with its own precompiled header ending here (see
// the build flags line); the other releases use /Yu against the stand-in
// header, which ignores the pragma.
#pragma hdrstop
#include "TextRes.h"

// The one static CTextRes that registers the prototype. The extension
// is "scr" and the folder ".\" (the data folder itself).
IMPLEMENT_RESOURCE(CTextRes, "scr", ".\\")

CTextRes::CTextRes()
{
}

CTextRes::~CTextRes()
{
    Unload();
}

void CTextRes::Unload()
{
    m_lines.erase(m_lines.begin(), m_lines.end());
}

#if !defined(ARC_FAMILY_2001)
// Look text up in the .kr lines and copy the .jp line with the same
// index to out. The match is exact and case-sensitive. Without a match
// the text is copied unchanged.
void CTextRes::Translate(const char* text, char* out)
{
    std::vector<std::string>::iterator kr;
    std::vector<std::string>::iterator jp;

    for (kr = m_phrases[0].begin(), jp = m_phrases[1].begin();
         kr != m_phrases[0].end() && jp != m_phrases[1].end();
         ++kr, ++jp)
    {
        if ((*kr).compare(text) == 0)
        {
            strcpy(out, (*jp).c_str());
            return;
        }
    }
    strcpy(out, text);
}
#endif

#if defined(ARC_FAMILY_2001)
// The 2001 family only splits the file into lines. The unused string
// local is built and destroyed, and is not used in between.
bool CTextRes::Load(const char* name)
{
    std::string unused;
    CDataFile file;

    file.Open(name, 0);
    int bytes = file.Size();
    if (bytes == -1)
    {
        // "파일 읽기 실패" ("file read failed")
        ShowError("\xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2 \xbd\xc7\xc6\xd0");
        ShowError(name);
        return false;
    }

    char* fileText = new char[bytes + 1];
    file.Read(fileText, bytes);
    file.Close();
    fileText[bytes] = 0;

    std::istrstream in(fileText);
    while (in)
    {
        char line[1000];
        in.getline(line, 1000);
        m_lines.push_back(std::string(line));
    }

    delete[] fileText;
    return true;
}
#else
bool CTextRes::Load(const char* name)
{
    int doTranslate = 1;    // both phrase files were found
    CDataFile file;

    file.Open(name, 0);
    int bytes = file.Size();
    if (bytes == -1)
    {
        // "파일 읽기 실패" ("file read failed")
        ShowError("\xc6\xc4\xc0\xcf \xc0\xd0\xb1\xe2 \xbd\xc7\xc6\xd0");
        ShowError(name);
        return false;
    }

    char* fileText = new char[bytes + 1];
    file.Read(fileText, bytes);
    file.Close();
    fileText[bytes] = 0;

    if (!noah::editionKorean()) {
    // The phrase file names: cut after the first '.' and append "kr" and
    // "jp", so shop.txt gives shop.kr and shop.jp. A dot in a folder
    // name is found first, so such names get the wrong phrase files.
    char phraseFile[2][256];
    strcpy(phraseFile[0], name);
    strcpy(phraseFile[1], name);
    const char* ext = strchr(name, '.');
    if (ext)
    {
        phraseFile[0][ext - name + 1] = 0;
        phraseFile[1][ext - name + 1] = 0;
        strcat(phraseFile[0], "kr");
#if defined(ARC_RELEASE_CHINA)
        // China uses "ch".
        strcat(phraseFile[1], "ch");
#else
        strcat(phraseFile[1], noah::editionChina() ? "ch" : "jp");
#endif
    }

    // Read each phrase file that exists into m_phrases[i], one line per
    // entry.
    for (int i = 0; i < 2; i++)
    {
        if (file.Open(phraseFile[i], 0))
        {
            bytes = file.Size();
            char* data = new char[bytes + 1];
            file.Read(data, bytes);
            file.Close();
            data[bytes] = 0;

            std::istrstream in(data);
            m_phrases[i].clear();
            while (in)
            {
                char line[1000];
                in.getline(line, 1000);

                // Cut the line at a carriage return. The test looks at
                // the character after the one just passed, so a '\r' in
                // the first column (an empty line of a CR/LF file) is
                // kept.
                char* p = line;
                while (*p++)
                {
                    if (*p == '\r')
                        *p = 0;
                }
                m_phrases[i].push_back(std::string(line));
            }
            delete[] data;
            data = 0;
        }
        else
        {
            doTranslate = 0;
        }
    }

    } else {
        doTranslate = 0;
    }

    char* chr;      // walks the main file's line

    // Split the file into lines. With both phrase files, every "..."
    // string of a line is replaced by its translation; the quotes stay.
    std::istrstream in(fileText);
    while (in)
    {
        char line[1000];
        in.getline(line, 1000);

        if (doTranslate)
        {
            char phrase[1000] = { 0 };      // the text inside the quotes
            char outLine[1000] = { ' ' };    // the translated line
            int inString = 0;
            int length = 0;
            char* start;

            chr = line;
            while (*chr)
            {
                if (*chr == '\r')
                {
                    *chr = 0;
                    outLine[length] = 0;
                    break;
                }
                if (*chr == '"')
                {
                    if (inString)
                    {
                        // Closing quote: append the translation, then
                        // the quote itself below.
                        inString = 0;
                        char translated[1000];
                        Translate(phrase, translated);
                        // The outLine buffer is not checked: a
                        // translation that makes the line longer than
                        // 1000 bytes overruns it.
                        memcpy(&outLine[length], translated, strlen(translated));
                        length += strlen(translated);
                        memset(phrase, 0, 1000);
                    }
                    else
                    {
                        // Opening quote: copy it and start collecting.
                        inString = 1;
                        start = chr + 1;
                        outLine[length] = *chr;
                        length++;
                        chr++;
                        continue;
                    }
                }
                if (inString)
                {
                    phrase[chr - start] = *chr;
                }
                else
                {
                    outLine[length] = *chr;
                    length++;
                }
                chr++;
            }
            strcpy(line, outLine);
        }
        m_lines.push_back(std::string(line));
    }

    delete[] fileText;
    fileText = 0;
    m_phrases[0].erase(m_phrases[0].begin(), m_phrases[0].end());
    m_phrases[1].erase(m_phrases[1].begin(), m_phrases[1].end());
    return true;
}
#endif

// The first line that contains label anywhere, not the line that is
// the label. This is how map objects find their script code.
//
// Bug: a substring match, so an object whose name is the tail
// of an earlier label (zone "b+" and label "bb+::Enter") gets the other
// object's code.
int CTextRes::FindLabel(std::string label)
{
    for (unsigned int i = 0; i < m_lines.size(); i++)
    {
        if (m_lines[i].find(label, 0) != std::string::npos)
            return i;
    }
    return -1;
}

std::string CTextRes::GetLine(int i)
{
    return m_lines[i];
}
