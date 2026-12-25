// Tokenizer.h - CTokenizer, splits one line of a text file into words.
//
// The class name comes from the game's own error string
// "Error in CTokenizer :: operator []". The small members are inline and
// shared by every file. Their order here is the order act_res.cpp emits
// them: constructor, operator[], size, destructor.

#ifndef ARC_TOKENIZER_H
#define ARC_TOKENIZER_H

#include "Common.h"
#include "App.h"
#include <vector>
#include <istream>
#include <stdlib.h>

class CTokenizer
{
public:
    CTokenizer() {}                 // 004054B0

    // Read one line (at most 1023 characters) from `in` and split it
    // into words.
    void ReadLine(std::istream& in);
    // Split `line` into words, replacing the old words.
    void Tokenize(const std::string& line);
    void ToLower(bool battleEvent = false);
    void ToUpper();

    // BUG-RSA-020: out-of-range word indices read past the end of the word list.
    int GetInt(int i) { return (i >= 0 && i < (int)m_words.size()) ? atoi(m_words[i].c_str()) : 0; }
    // Tokenize through a second inline name. Defined after GetInt so the
    // emitted order matches the original.
    void Split(const std::string& line) { Tokenize(line); }
    // Word `i` read with atof and cut to an int, for the coordinates of
    // the battle event commands.
    int GetNum(int i) { return (i >= 0 && i < (int)m_words.size()) ? (int)atof(m_words[i].c_str()) : 0; }

    // BUG-RSA-020: an index past the end shows an error box and then one box per
    // word, but still reads the vector out of range afterwards.
    std::string& operator[](int i)
    {
        static std::string s_empty;
        if (i < 0 || i >= (int)m_words.size())
        {
            ShowError("Error in CTokenizer :: operator []");
            for (int j = 0; j < (int)m_words.size(); j++)
                ShowError(m_words[j].c_str());
            s_empty = "";
            return s_empty;
        }
        return m_words[i];
    }

    int size() { return m_words.size(); }

    ~CTokenizer() {}                // 00405560

protected:
    std::vector<std::string> m_words;   // +0x00
};

#endif // ARC_TOKENIZER_H
