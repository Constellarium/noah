// ui_rsa.cpp - the line tokenizer used by the script and data readers, the
// menu-text translation table, and small text helpers.
//
// CTokenizer splits one line of a text file into words. The .rsa scripts,
// Name.txt, the battle events and many tables are read through it.
//
// The Korean menu strings in the code are keys: WinMain loads
// message_kr.txt and message_jp.txt into two parallel tables, and Translate
// returns the Japanese line with the same number.
//
// The <%word%> tag helpers are used by the book reader.

#include "Common.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <strstream>
#include "App.h"
#include "DataFile.h"
#include "Tokenizer.h"
#include "platform/settings.h"
#include "Music.h"
#if !defined(ARC_FAMILY_2001)
// The 2001 releases build without UI.h, so inlined string assigns push -1
// as their retail code does.
#include "UI.h"
#endif

#if !defined(ARC_FAMILY_2001)
// LoadMessages reads into this, and Translate returns it: each Translate
// call overwrites the previous result.
static char s_line[1000];

// [0] the Korean keys (message_kr.txt), [1] the Japanese lines
// (message_jp.txt), one entry per line. Declared after s_line because
// precompiled-header .bss is laid out in reverse declaration order, and the
// original has s_messages first.
static std::vector<std::string> s_messages[2];
#endif

// A "quoted" word may hold spaces, and "//" starts a comment. The `< 0` and
// `>= 0` tests keep a byte with the top bit set (half of a Korean
// character) from counting as a space.
void CTokenizer::Tokenize(const std::string& line)
{
    int len = line.size();
    int quoted = 0;                 // set, never read
    char buffer[1024];
    int count = 0;                  // bytes in `buffer`
    int state = 1;

    m_words.erase(m_words.begin(), m_words.end());

    for (int i = 0; i < len; i++)
    {
        switch (state)
        {
        case 0:     // inside quotes: only a closing quote ends the word
            if (line[i] == '"')
            {
                buffer[count] = 0;
                m_words.push_back(std::string(buffer));
                state = 2;
                count = 0;
            }
            else
            {
                // BUG-RSA-010: a word longer than 1024 bytes overflows the tokenizer buffer.
                if (count < (int)sizeof(buffer) - 1)
                {
                    buffer[count] = line[i];
                    count++;
                }
            }
            break;

        case 2:     // between words: the first non-space starts a word,
                    // and is read again in state 1
            if (!isspace(line[i]) || line[i] < 0)
            {
                state = 1;
                i--;
            }
            break;

        case 1:     // inside a word
            // BUG-RSA-012: // inside a word ends the line and drops the word before it.
            if (line[i] == '/' && i + 1 < len && line[i + 1] == '/')
            {
                if (count > 0)
                {
                    buffer[count] = 0;
                    m_words.push_back(std::string(buffer));
                }
                return;
            }
            if (isspace(line[i]) && line[i] >= 0)
            {
                if (count > 0)
                {
                    buffer[count] = 0;
                    m_words.push_back(std::string(buffer));
                    count = 0;
                }
                state = 2;
            }
            else if (line[i] == '"')
            {
                // BUG-RSA-011: a quote inside an unquoted word throws away the start of the word.
                if (count > 0)
                {
                    buffer[count] = 0;
                    m_words.push_back(std::string(buffer));
                    count = 0;
                }
                state = 0;
            }
            else
            {
                // BUG-RSA-010: a word longer than 1024 bytes overflows the tokenizer buffer.
                if (count < (int)sizeof(buffer) - 1)
                {
                    buffer[count] = line[i];
                    count++;
                }
            }
            break;
        }
    }

    if (state != 2 && count > 0)
    {
        buffer[count] = 0;
        m_words.push_back(std::string(buffer));
    }
}

// A byte with the top bit set is the first half of a Korean (DBCS)
// character, so the byte after it is skipped as well.
//
// The fan translation's ArcExe.exe patches this function to return at once
// (RET), so uppercase letters stay in its translations. This file builds
// the unpatched function.
void CTokenizer::ToLower(bool battleEvent)
{
    const bool keepCase = noah::settings::current().scriptUppercase;
    std::vector<std::string> original;
    if (keepCase)
        original = m_words;

    for (int i = 0; i < m_words.size(); i++)
    {
        std::string& w = m_words[i];
        for (int j = 0; j < w.size(); j++)
        {
            if (w[j] > 0)
            {
                if (isupper(w[j]))
                    w[j] += 0x20;
            }
            else
                j++;
        }
    }

    if (!keepCase || m_words.empty())
        return;

    auto restore = [&](size_t i) {
        if (i < m_words.size() && i < original.size())
            m_words[i] = original[i];
    };
    const std::string& cmd = m_words[0];
    if (cmd == "say" || cmd == "shout" || cmd == "ear" || cmd == "monologue")
        restore(battleEvent ? 2 : 1);
    else if (cmd == "choose")
    {
        for (size_t i = 1; i < m_words.size(); i++)
            restore(i);
    }
    else if (cmd == "header" || cmd == "error")
        restore(1);
    else if (cmd == "msg" && !battleEvent)
        restore(1);
}

// Unused, but present in the original.
void CTokenizer::ToUpper()
{
    for (int i = 0; i < m_words.size(); i++)
    {
        std::string& w = m_words[i];
        for (int j = 0; j < w.size(); j++)
        {
            if (w[j] > 0)
            {
                if (islower(w[j]))
                    w[j] -= 0x20;
            }
            else
                j++;
        }
    }
}

void CTokenizer::ReadLine(std::istream& in)
{
    char buffer[0x400];
    in.getline(buffer, 0x400);
    Tokenize(std::string(buffer));
}

int __fastcall FileExists(const char* path)
{
    if (path == NULL || *path == 0)
        return 0;

    CDataFile pack;
    if (pack.Open(path, 0))
    {
        pack.Close();
        return 1;
    }
    FILE* fp = fopen(path, "rb");
    return fp ? fclose(fp) == 0 : 0;
}

int __fastcall CountTags(const char* text)
{
    int len = strlen(text);
    int i = 0;
    int n = 0;
    while (i < len)
    {
        if (text[i] == '<' && text[i + 1] == '%')
        {
            n++;
            i++;
        }
        i++;
    }
    return n;
}

std::string __fastcall GetTag(const char* text, int index)
{
    char buffer[256];
    int len = strlen(text);
    int i = 0;
    int num = 0;                    // tags passed so far
    int n = 0;                      // bytes in `buffer`
    while (i < len)
    {
        if (text[i] == '<' && text[i + 1] == '%')
        {
            if (num == index)
            {
                i += 2;
                // BUG-RSA-014: no limit on `n`; a tag longer than 255 bytes, or a
                // "<%" that is never closed, runs past `buffer`.
                while (i < len)
                {
                    if (text[i] == '%' && i + 1 < len && text[i + 1] == '>')
                        break;
                    if (n < (int)sizeof(buffer) - 1)
                    {
                        buffer[n] = text[i];
                        n++;
                    }
                    i++;
                }
                buffer[n] = 0;
                return std::string(buffer);
            }
            num++;
            i++;
        }
        i++;
    }
    // BUG-RSA-032: an invalid tag index returns a string built from an uninitialised buffer.
    ShowError("keyword find error : invalid index");
    return std::string("");
}

#if !defined(ARC_FAMILY_2001)
void __fastcall LoadMessages(const char* keyFile, const char* textFile)
{
    CDataFile file;
    const char* fileNames[2] = { keyFile, textFile };
    int i;
    int len;
    char* text;

    for (i = 0; i < 2; i++)
    {
        // BUG-RSA-031: LoadMessages does not check that the file opened.
        if (!file.Open(fileNames[i], 0))
            return;
        len = file.Size();
        if (len < 0)
        {
            file.Close();
            return;
        }
        text = new char[len + 1];
        file.Read(text, len);
        file.Close();
        text[len] = 0;

        std::istrstream lines(text);
        s_messages[i].clear();
        while (lines)
        {
            lines.getline(s_line, 1000);
            // The test reads the byte after the one just checked, so a
            // '\r' in the first position would stay; the files have
            // none there.
            char* p = s_line;
            while (*p++)
            {
                if (*p == '\r')
                    *p = 0;
            }
            s_messages[i].push_back(s_line);    // a temporary std::string
        }
        // BUG-RSA-031: text is an array, so it needs delete[].
        delete[] text;
        text = 0;
    }
}

// Compares only up to the end of `line`, so a longer `key` that starts with
// the line also matches.
int __fastcall MatchLine(const char* line, const char* key)
{
    if (*line == 0 || *line == '\r')
        return 0;
    while (*line != 0 && *line != '\r')
    {
        if (*line != *key)
            return 0;
        line++;
        key++;
    }
    return 1;
}

unsigned short __fastcall CopyLine(const char* line, char* out)
{
    if (*line == '\r')
    {
        out[0] = 0;
        out[1] = '\r';
        return 2;
    }
    unsigned short n = 0;
    while (*line != '\r')
    {
        out[n] = *line;
        n++;
        line++;
    }
    out[n] = 0;
    out[n + 1] = '\r';
    return n + 2;
}

// An unknown key is returned unchanged, which is why an untranslated menu
// entry shows up in Korean.
char* __fastcall Translate(const char* key)
{
    std::vector<std::string>::iterator kr = s_messages[0].begin();
    std::vector<std::string>::iterator jp = s_messages[1].begin();
    for (; kr != s_messages[0].end() && jp != s_messages[1].end(); kr++, jp++)
    {
        if ((*kr).compare(key) == 0)
        {
            strcpy(s_line, (*jp).c_str());
            return s_line;
        }
    }
    return (char*)key;
}
#endif
