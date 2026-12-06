// Utilities used by the program

#ifndef UTILITIES_H // if not defined
#define UTILITIES_H
#include <iostream>
#include <string>
#include <vector>
#include <set>
#include <sstream>
#include <ctime>
#include <cstdlib>
#include <cctype>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
using namespace std;

inline string trim(const string &text) {
    size_t start = text.find_first_not_of(" \t\r\n");   // ignore trailing spaces/tabs etc
    if (start == string::npos) { // maximum length of string
        return "";
    }
    size_t end = text.find_last_not_of(" \t\r\n");  // ignore leading spaces/tabs etc
    return text.substr(start, end - start + 1);
}

inline string to_lower(string text) {
    for (size_t i = 0; i < text.size(); i++)
    {
        text[i] = tolower(text[i]);
    }
    return text;
}

// split line by removing delimitor 
inline vector<string> split(const string &line, char separator) {
    vector<string> parts;
    string part;
    stringstream stream(line); // Reads from string
    while (getline(stream, part, separator)) {
        parts.push_back(part);
    }
    return parts;
}

// Current date as YYYY-MM-DD.
inline string today_date() {
    time_t now = time(0); // int overflows after the year 2038
    tm* local = localtime(&now); 
    char arr[11]; // One extra for null pointer
    strftime(arr, sizeof(arr), "%Y-%m-%d", local);
    return string(arr);
}

// Password Encryption
inline string simple_hash(const string &text) {
    unsigned long hash = 5381;
    for (size_t i = 0; i < text.size(); i++) {
        hash = hash * 33 + (unsigned char)text[i];
    }
    return to_string(hash);
}

// Remove filler words
inline set<string> extract_keywords(const string &text) {
    static const set<string> stop_words = {
        "the", "and", "with", "for", "has", "have", "was", "are", "its",
        "this", "that", "from", "near", "inside", "some", "very", "lost", "found", "item"
    };
    set<string> keywords;
    string word;
    string lower = to_lower(text) + " ";
    for (size_t i = 0; i < lower.size(); i++) {
        if (isalnum((unsigned char)lower[i])) { // Extracting words from text (removes spaces, commas etc)
            word += lower[i];
        }
        else {
            if (word.size() >= 3 && stop_words.count(word) == 0) { // discards short words and fillers
                keywords.insert(word);
            }
            word = "";
        }
    }
    return keywords;
}

#endif