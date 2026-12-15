#ifndef SEARCHTEXT_H
#define SEARCHTEXT_H

#include <string>
#include "core/TextParser.h"

// What a person typed into a search box (Q1, Q2), kept as a small value:
// spaces at the ends removed and lower case, so "  Ayesha" and "ayesha" are the same.
// Typed alone, "#exam" or "@ali" is read with the program's one TextParser and
// becomes "exam" or "ali", so the symbol does not stop a match.
// Matching is one comparison operator below: a <= b means "a is part of b".
class SearchText {
private:
    std::string text;

    static std::string lowerTrimmed(const std::string& typed) {
        int start = 0;
        int end = (int)typed.length();
        while (start < end && (typed[start] == ' ' || typed[start] == '\t' || typed[start] == '\n')) start++;
        while (end > start && (typed[end - 1] == ' ' || typed[end - 1] == '\t' || typed[end - 1] == '\n')) end--;
        std::string result = typed.substr(start, end - start);
        for (int i = 0; i < (int)result.length(); i++)
            if (result[i] >= 'A' && result[i] <= 'Z') result[i] = (char)(result[i] - 'A' + 'a');
        return result;
    }

public:
    SearchText() : text("") {}

    explicit SearchText(const std::string& typed) : text(lowerTrimmed(typed)) {
        TextParser parser(text);
        if (parser.size() == 1 && parser[0].isLink()) text = parser[0].value();
    }

    const std::string& getText() const { return text; }
    bool isEmpty() const { return text.empty(); }
};

// "part <= whole": the part appears somewhere in the whole (like a subset is <= its set).
// The empty text is part of every text.
inline bool operator<=(const SearchText& part, const SearchText& whole) {
    return whole.getText().find(part.getText()) != std::string::npos;
}

#endif
