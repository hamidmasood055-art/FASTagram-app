#ifndef TEXTPARSER_H
#define TEXTPARSER_H

#include <string>
#include "core/TextToken.h"
#include "core/ValidationException.h"

// The one text parser of the program (P6, Q2, B8): splits a caption into runs: plain text,
// #tags, @mentions and web addresses, plain, *bold* or _italic_. Every TextLayout owns
// one; search reuses it. A # or @ starts a link only at the start of a word ("mail@x" stays text).
// A * or _ starts a style only before a word, and only if the same sign closes it after a word
// of the same line ("5 * 3" and snake_case stay text).
// Owns its token array, so it follows the rule of three.
class TextParser {
private:
    TextToken* tokens;   // owned: new[] here, delete[] in the destructor
    int count;
    int capacity;

    static bool isLetterOrDigit(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
    }

    // Tags use letters, digits and _; usernames may also contain '.'.
    static bool isNameChar(char c, bool mention) { return isLetterOrDigit(c) || c == '_' || (mention && c == '.'); }

    // The characters a web address may hold. A '%' must be followed by two hex digits ("%20"), and
    // quotes are never part of it: the address is handed to the operating system when it is clicked.
    static bool isHexDigit(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
    static bool isWebChar(const std::string& text, int at) {
        char c = text[at];
        if (c == '%') return at + 2 < (int)text.length() && isHexDigit(text[at + 1]) && isHexDigit(text[at + 2]);
        return isLetterOrDigit(c) || std::string("-._~:/?#@!&=+,;").find(c) != std::string::npos;
    }

    // One past the last character of the web address that starts here; 0 if none does.
    static int webEnd(const std::string& text, int at, int limit) {
        int scheme = text.compare(at, 7, "http://") == 0 ? 7 : (text.compare(at, 8, "https://") == 0 ? 8 : 0);
        if (scheme == 0) return 0;
        int end = at + scheme;
        while (end < limit && isWebChar(text, end)) end++;
        while (end > at + scheme && std::string(".,!?:;").find(text[end - 1]) != std::string::npos) end--;   // the sentence's own sign
        return end > at + scheme ? end : 0;
    }

    // Where the style that starts at `at` with * or _ ends; -1 when the sign is just a sign.
    static int closingSign(const std::string& text, int at) {
        char sign = text[at];
        int n = (int)text.length();
        if (at > 0 && isLetterOrDigit(text[at - 1])) return -1;
        if (at + 1 >= n || text[at + 1] == ' ' || text[at + 1] == '\n' || text[at + 1] == sign) return -1;
        for (int i = at + 2; i < n && text[i] != '\n'; i++)
            if (text[i] == sign && text[i - 1] != ' ' && (i + 1 == n || !isLetterOrDigit(text[i + 1]))) return i;
        return -1;
    }

    void add(TokenKind kind, const std::string& text, bool bold = false, bool italic = false) {
        if (text.empty()) return;
        if (count == capacity) {
            int newCapacity = capacity * 2;
            TextToken* bigger = new TextToken[newCapacity];
            for (int i = 0; i < count; i++) bigger[i] = tokens[i];
            delete[] tokens;
            tokens = bigger;
            capacity = newCapacity;
        }
        tokens[count] = TextToken(kind, text, bold, italic);
        count++;
    }

    void copyFrom(const TextParser& other) {
        for (int i = 0; i < other.count; i++) tokens[i] = other.tokens[i];
        count = other.count;
    }

public:
    TextParser() : tokens(new TextToken[4]), count(0), capacity(4) {}

    explicit TextParser(const std::string& text) : tokens(new TextToken[4]), count(0), capacity(4) { parse(text); }

    TextParser(const TextParser& other) : tokens(new TextToken[other.capacity]), count(0), capacity(other.capacity) {
        copyFrom(other);
    }

    TextParser& operator=(const TextParser& other) {
        if (this != &other) {
            TextToken* fresh = new TextToken[other.capacity];   // allocate first, then swap in
            delete[] tokens;
            tokens = fresh;
            capacity = other.capacity;
            copyFrom(other);
        }
        return *this;
    }

    ~TextParser() { delete[] tokens; }

    void parse(const std::string& text) {
        count = 0;
        std::string plain = "";
        int n = (int)text.length();
        int boldEnd = -1;     // where the style that is on now ends (-1 = off)
        int italicEnd = -1;
        int i = 0;
        while (i < n) {
            char c = text[i];
            bool bold = boldEnd >= 0;
            bool italic = italicEnd >= 0;
            if (i == boldEnd || i == italicEnd) {   // the closing sign: not shown
                add(TOKEN_TEXT, plain, bold, italic);
                plain = "";
                if (i == boldEnd) boldEnd = -1;
                else italicEnd = -1;
                i++;
                continue;
            }
            if ((c == '*' && !bold) || (c == '_' && !italic)) {
                int close = closingSign(text, i);
                int outer = c == '*' ? italicEnd : boldEnd;
                if (close >= 0 && (outer < 0 || close < outer)) {   // styles may sit inside each other, not cross
                    add(TOKEN_TEXT, plain, bold, italic);
                    plain = "";
                    if (c == '*') boldEnd = close;
                    else italicEnd = close;
                    i++;
                    continue;
                }
            }
            int limit = n;   // a link ends where its style ends
            if (boldEnd >= 0) limit = boldEnd;
            if (italicEnd >= 0 && italicEnd < limit) limit = italicEnd;
            bool mention = (c == '@');
            bool wordStart = (i == 0) || !isNameChar(text[i - 1], true) || (i > 0 && text[i - 1] == '_' && italic);
            int web = wordStart ? webEnd(text, i, limit) : 0;
            if (web > 0) {
                add(TOKEN_TEXT, plain, bold, italic);
                plain = "";
                add(TOKEN_WEB, text.substr(i, web - i), bold, italic);
                i = web;
            } else if ((c == '#' || mention) && wordStart && i + 1 < limit && isNameChar(text[i + 1], mention) && text[i + 1] != '.') {
                add(TOKEN_TEXT, plain, bold, italic);
                plain = "";
                int end = i + 1;
                while (end < limit && isNameChar(text[end], mention)) end++;
                while (mention && end > i + 1 && text[end - 1] == '.') end--;   // "see @ali." - the dot ends the sentence
                add(mention ? TOKEN_MENTION : TOKEN_TAG, text.substr(i, end - i), bold, italic);
                i = end;
            } else {
                plain += c;
                i++;
            }
        }
        add(TOKEN_TEXT, plain);
    }

    // The whole text as one plain run: nothing is read in it (text boxes).
    void setPlain(const std::string& text) {
        count = 0;
        add(TOKEN_TEXT, text);
    }

    int size() const { return count; }

    const TextToken& operator[](int index) const {
        if (index < 0 || index >= count) throw ValidationException("text token index out of range");
        return tokens[index];
    }

    // True if the text contains #tag (compared without # and ignoring case).
    bool hasTag(const std::string& tag) const {
        for (int i = 0; i < count; i++)
            if (tokens[i].getKind() == TOKEN_TAG && tokens[i].value() == tag) return true;
        return false;
    }
};

#endif
