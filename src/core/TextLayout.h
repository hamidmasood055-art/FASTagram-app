#ifndef TEXTLAYOUT_H
#define TEXTLAYOUT_H

#include <string>
#include "raylib.h"
#include "core/EmojiPiece.h"
#include "core/EmojiSheet.h"
#include "core/SpacePiece.h"
#include "core/TextParser.h"
#include "core/TextPiece.h"
#include "core/UrduPiece.h"
#include "core/WordPiece.h"

// B8: the text layout of the program. It splits a text into runs (pieces: words in a style,
// Urdu words (B3), colour emoji (B4), spaces), measures them, wraps them into lines and answers
// which link is under a point. Captions, comments and messages each own one.
// The pieces are made once, when the text is set; layout() then works at any width and size.
// A text whose first letter is Urdu runs from the right: its lines start at the right edge.
// Owns its pieces, so it is never copied.
class TextLayout {
private:
    TextParser parser;
    TextPiece** pieces;   // owned: each piece and the array
    int count;
    int capacity;
    bool rightToLeft;     // the direction of the whole text
    bool mixed;           // at least one right-to-left piece: lines must be put in visual order

    static const int LONGEST_WORD = 20;   // longer words may break, so a long address never leaves the card

    void clear() {
        for (int i = 0; i < count; i++) delete pieces[i];
        count = 0;
        rightToLeft = false;
        mixed = false;
    }

    void add(TextPiece* piece) {
        if (count == capacity) {
            int newCapacity = capacity * 2;
            TextPiece** bigger = new TextPiece*[newCapacity];
            for (int i = 0; i < count; i++) bigger[i] = pieces[i];
            delete[] pieces;
            pieces = bigger;
            capacity = newCapacity;
        }
        pieces[count] = piece;
        count++;
    }

    // ----- splitting into pieces -----

    enum WordScript { SCRIPT_PLAIN, SCRIPT_URDU, SCRIPT_URDU_DIGITS };

    static bool isUrduDigit(int c) { return (c >= 0x0660 && c <= 0x0669) || (c >= 0x06F0 && c <= 0x06F9); }
    static bool isUrdu(int c) {
        return (c >= 0x0600 && c <= 0x06FF) || (c >= 0x0750 && c <= 0x077F) || (c >= 0x08A0 && c <= 0x08FF)
            || (c >= 0xFB50 && c <= 0xFDFF) || (c >= 0xFE70 && c <= 0xFEFC);
    }
    static bool isInvisible(int c) { return (c >= 0x200B && c <= 0x200F) || (c >= 0xFE00 && c <= 0xFE0F) || c == 0xFEFF; }

    void addWord(const std::string& word, WordScript script, int token, const TextToken& style) {
        if (word.empty()) return;
        if (script != SCRIPT_PLAIN) {
            add(new UrduPiece(token, word, script == SCRIPT_URDU_DIGITS, style.isBold()));
            return;
        }
        add(new WordPiece(token, word, style.isBold(), style.isItalic()));
    }

    void splitToken(int token) {
        const TextToken& part = parser[token];
        const std::string& text = part.getText();
        std::string word = "";
        int letters = 0;
        WordScript script = SCRIPT_PLAIN;
        int i = 0;
        while (i < (int)text.length()) {
            int bytes = 1;
            int c = GetCodepointNext(&text[i], &bytes);
            if (c == ' ' || c == '\n') {
                addWord(word, script, token, part);
                word = "";
                letters = 0;
                add(new SpacePiece(token, c == '\n'));
                i += bytes;
                continue;
            }
            if (isInvisible(c)) {   // a joiner inside an Urdu word shapes it; anywhere else it is nothing
                if (script == SCRIPT_URDU && !word.empty()) word += text.substr(i, bytes);
                i += bytes;
                continue;
            }
            int emojiBytes = 0;
            int emoji = isUrdu(c) ? -1 : EmojiSheet::get().find(text, i, emojiBytes);
            if (emoji >= 0) {
                addWord(word, script, token, part);
                word = "";
                letters = 0;
                add(new EmojiPiece(token, emoji));
                i += emojiBytes;
                continue;
            }
            WordScript now = isUrduDigit(c) ? SCRIPT_URDU_DIGITS : (isUrdu(c) ? SCRIPT_URDU : SCRIPT_PLAIN);
            if (now != script) {
                addWord(word, script, token, part);
                word = "";
                letters = 0;
                script = now;
            }
            if (now == SCRIPT_PLAIN && letters == LONGEST_WORD) {
                WordPiece* start = new WordPiece(token, word, part.isBold(), part.isItalic());
                start->joinNext();
                add(start);
                word = "";
                letters = 0;
            }
            word += text.substr(i, bytes);
            letters++;
            i += bytes;
        }
        addWord(word, script, token, part);
    }

    void rebuild() {
        clear();
        for (int t = 0; t < parser.size(); t++) splitToken(t);
        bool decided = false;
        for (int i = 0; i < count; i++) {
            PieceFlow flow = pieces[i]->flow();
            if (flow == FLOW_RIGHT_TO_LEFT) mixed = true;
            if (!decided && (flow == FLOW_RIGHT_TO_LEFT || flow == FLOW_LEFT_TO_RIGHT)) {   // the first real letter decides
                rightToLeft = flow == FLOW_RIGHT_TO_LEFT;
                decided = true;
            }
        }
    }

    // ----- lines -----

    // One past the last piece of the line that starts at `start`.
    int lineEnd(int start, float width, int fontSize) const {
        float used = 0.0f;
        int i = start;
        while (i < count && !pieces[i]->endsLine()) {
            int next = i + 1;
            float wide = pieces[i]->width(fontSize);
            if (!pieces[i]->isSpace()) {
                while (next < count && !pieces[next]->isSpace()) {   // pieces without a space between stay together
                    wide += pieces[next]->width(fontSize);
                    next++;
                }
                if (wide > width) {   // unless they can fit no line
                    next = i + 1;
                    wide = pieces[i]->width(fontSize);
                }
                if (used > 0.0f && used + wide > width) return i;
            }
            used += wide;
            i = next;
        }
        return i;
    }

    // The flow a neutral piece takes: that of its neighbours if they agree, else the text's.
    bool flowsLeftToRight(int first, int last, int at) const {
        bool before = !rightToLeft;   // true = left to right
        bool after = !rightToLeft;
        for (int i = at - 1; i >= first; i--) {
            PieceFlow flow = pieces[i]->flow();
            if (flow == FLOW_LEFT_TO_RIGHT || flow == FLOW_RIGHT_TO_LEFT) {
                before = flow == FLOW_LEFT_TO_RIGHT;
                break;
            }
        }
        for (int i = at + 1; i < last; i++) {
            PieceFlow flow = pieces[i]->flow();
            if (flow == FLOW_NUMBER) {   // a number belongs to the words before it
                after = before;
                break;
            }
            if (flow == FLOW_LEFT_TO_RIGHT || flow == FLOW_RIGHT_TO_LEFT) {
                after = flow == FLOW_LEFT_TO_RIGHT;
                break;
            }
        }
        if (pieces[at]->flow() == FLOW_NUMBER) return before;
        return before == after ? before : !rightToLeft;
    }

    // Unicode's rule, kept to three levels: 0 = left to right, 1 = right to left, 2 = left to
    // right inside right to left. Whole runs of level 2 turn round, then runs of level 1 and 2.
    void putInVisualOrder(int first, int last, int* order, int* levels) const {
        int n = last - first;
        for (int i = 0; i < n; i++) {
            order[i] = first + i;
            PieceFlow flow = pieces[first + i]->flow();
            if (flow == FLOW_RIGHT_TO_LEFT) levels[i] = 1;
            else if (flow == FLOW_LEFT_TO_RIGHT) levels[i] = rightToLeft ? 2 : 0;
            else if (flow == FLOW_NUMBER) levels[i] = rightToLeft || !flowsLeftToRight(first, last, first + i) ? 2 : 0;
            else levels[i] = flowsLeftToRight(first, last, first + i) ? (rightToLeft ? 2 : 0) : 1;
        }
        for (int level = 2; level >= 1; level--) {
            int i = 0;
            while (i < n) {
                if (levels[order[i] - first] < level) {
                    i++;
                    continue;
                }
                int end = i;
                while (end < n && levels[order[end] - first] >= level) end++;
                for (int a = i, b = end - 1; a < b; a++, b--) {
                    int keep = order[a];
                    order[a] = order[b];
                    order[b] = keep;
                }
                i = end;
            }
        }
    }

    // One line: pieces first..last-1, its top at y. Draws it if asked, notes in hit the token
    // under point, and returns the line's height.
    float doLine(int first, int last, float x, float y, float width, int fontSize, Color normal, Color link, bool draw,
                 Vector2 point, int& hit) const {
        int end = last;
        while (end > first && pieces[end - 1]->isSpace()) end--;   // spaces at the end of a line do not count
        float above = (float)fontSize;
        float below = 6.0f;
        float total = 0.0f;
        for (int i = first; i < end; i++) {
            if (pieces[i]->above(fontSize) > above) above = pieces[i]->above(fontSize);
            if (pieces[i]->below(fontSize) > below) below = pieces[i]->below(fontSize);
            total += pieces[i]->width(fontSize);
        }
        if (end == first || (!draw && (point.y < y - 3.0f || point.y > y + above + below))) return above + below;

        int n = end - first;
        int* order = new int[n];
        int* levels = new int[n];
        for (int i = 0; i < n; i++) {
            order[i] = first + i;
            levels[i] = 0;
        }
        if (mixed) putInVisualOrder(first, end, order, levels);
        float pen = rightToLeft ? x + width - total : x;
        for (int k = 0; k < n; k++) {
            const TextPiece& piece = *pieces[order[k]];
            int token = piece.getToken();
            float wide = piece.width(fontSize);
            if (draw)
                piece.draw(pen, y + above, fontSize, parser[token].isLink() ? link : normal, levels[order[k] - first] == 1);
            if (!piece.isSpace() && CheckCollisionPointRec(point, Rectangle{ pen, y - 3.0f, wide, above + below })) hit = token;
            pen += wide;
        }
        delete[] order;
        delete[] levels;
        return above + below;
    }

    float walk(float x, float y, float width, int fontSize, Color normal, Color link, bool draw, Vector2 point, int& hit) const {
        float top = y;
        int i = 0;
        while (i < count) {
            int end = lineEnd(i, width, fontSize);
            y += doLine(i, end, x, y, width, fontSize, normal, link, draw, point, hit);
            i = end;
            if (i < count && pieces[i]->endsLine()) {
                i++;
                if (i == count) y += fontSize + 6.0f;   // a line break at the very end opens an empty line
            }
        }
        return y - top;
    }

public:
    TextLayout() : pieces(new TextPiece*[8]), count(0), capacity(8), rightToLeft(false), mixed(false) {}
    explicit TextLayout(const std::string& text) : pieces(new TextPiece*[8]), count(0), capacity(8), rightToLeft(false), mixed(false) {
        parse(text);
    }

    TextLayout(const TextLayout&) = delete;
    TextLayout& operator=(const TextLayout&) = delete;

    ~TextLayout() {
        clear();
        delete[] pieces;
    }

    // Rich text: links, *bold* and _italic_ are read by the program's one TextParser.
    void parse(const std::string& text) {
        parser.parse(text);
        rebuild();
    }

    // The text exactly as typed (a text box shows the * and _ signs).
    void setPlain(const std::string& text) {
        parser.setPlain(text);
        rebuild();
    }

    const TextParser& getParser() const { return parser; }
    const TextToken& operator[](int token) const { return parser[token]; }
    bool isRightToLeft() const { return rightToLeft; }
    int pieceCount() const { return count; }

    // Wraps the text into width; links get the link colour. When draw is false it only
    // measures. Returns the height used (0 for empty text).
    float layout(float x, float y, float width, int fontSize, Color normal, Color link, bool draw) const {
        int hit = -1;
        return walk(x, y, width, fontSize, normal, link, draw, Vector2{ -10000.0f, -10000.0f }, hit);
    }

    // Which token is drawn under this point when the text is laid out at x, y in width
    // (P6: a click on a link)? -1 for none. Same walk as layout().
    int tokenAt(float x, float y, float width, int fontSize, Vector2 point) const {
        int hit = -1;
        walk(x, y, width, fontSize, BLANK, BLANK, false, point, hit);
        return hit;
    }

    // The width of the whole text on one line.
    float oneLineWidth(int fontSize) const {
        float total = 0.0f;
        for (int i = 0; i < count; i++) total += pieces[i]->width(fontSize);
        return total;
    }

    // Only the first line, with "..." when there is more (a shared post's caption); y is the top of ordinary letters.
    void drawFirstLine(float x, float y, float width, int fontSize, Color color) const {
        if (count == 0) return;
        float dots = (float)MeasureText("...", fontSize);
        bool cut = lineEnd(0, width, fontSize) < count;
        float room = cut ? width - dots - 4.0f : width;
        int hit = -1;
        int end = lineEnd(0, room, fontSize);
        float above = (float)fontSize;   // a taller (Urdu) line reaches up, so its letters stand where others would
        for (int i = 0; i < end; i++)
            if (pieces[i]->above(fontSize) > above) above = pieces[i]->above(fontSize);
        doLine(0, end, rightToLeft && cut ? x + dots + 4.0f : x, y + fontSize - above, room, fontSize, color, color, true, Vector2{ -10000.0f, -10000.0f }, hit);
        if (!cut) return;
        float used = 0.0f;
        for (int i = 0; i < end; i++) used += pieces[i]->width(fontSize);
        if (used > room) used = room;
        DrawText("...", (int)(rightToLeft ? x + width - used - dots - 2.0f : x + used + 2.0f), (int)y, fontSize, color);
    }
};

#endif
