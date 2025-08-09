#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <string>
#include <unordered_set>

class Dictionary {
public:

    Dictionary(const std::string& filename);

    bool isWordValid(const std::string& word) const;

private:
    std::unordered_set<std::string> m_wordSet;
};

#endif
