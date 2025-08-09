
#include "Dictionary.h"
#include <fstream>
#include <iostream>
#include <algorithm>
using namespace std;
Dictionary::Dictionary(const string& filename) {
    ifstream file(filename);

    if (!file.is_open()) {
        cout << "ERROR: Could not open dictionary file: " << filename << endl;
        return;
    }

    string word;

    while (getline(file, word)) {

        transform(word.begin(), word.end(), word.begin(), ::toupper);


        if (!word.empty() && word.back() == '\r') {
            word.pop_back();
        }

        if (!word.empty()) {
             m_wordSet.insert(word);
        }
    }

    file.close();
}

bool Dictionary::isWordValid(const string& word) const {

    return m_wordSet.count(word) > 0;
}
