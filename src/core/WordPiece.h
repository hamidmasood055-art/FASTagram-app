#ifndef WORDPIECE_H
#define WORDPIECE_H

#include <string>
#include "raylib.h"
#include "rlgl.h"
#include "core/TextPiece.h"

// A word (or part of one) in the ordinary font, plain, bold or italic (B8).
// raylib's font has one style only, so bold is the word drawn twice, one pixel apart, and
// italic is the word drawn on a slanted page.
class WordPiece : public TextPiece {
private:
    std::string text;
    bool bold;
    bool italic;
    bool joined;        // the next piece continues this word, so a letter's gap follows
    PieceFlow flowKind;

    static bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (unsigned char)c >= 0x80; }

    static PieceFlow flowOf(const std::string& word) {
        bool digit = false;
        for (int i = 0; i < (int)word.length(); i++) {
            if (isLetter(word[i])) return FLOW_LEFT_TO_RIGHT;
            if (word[i] >= '0' && word[i] <= '9') digit = true;
        }
        return digit ? FLOW_NUMBER : FLOW_NEUTRAL;
    }

    // "(!" inside right-to-left text reads from the right: the signs swap places and brackets turn round.
    static std::string mirrored(const std::string& signs) {
        static const std::string from = "()[]{}<>";
        static const std::string to = ")(][}{><";
        std::string result = "";
        for (int i = (int)signs.length() - 1; i >= 0; i--) {
            std::string::size_type at = from.find(signs[i]);
            result += at == std::string::npos ? signs[i] : to[at];
        }
        return result;
    }

public:
    WordPiece(int tokenIndex, const std::string& word, bool isBold, bool isItalic)
        : TextPiece(tokenIndex), text(word), bold(isBold), italic(isItalic), joined(false), flowKind(flowOf(word)) {}

    void joinNext() { joined = true; }

    PieceFlow flow() const override { return flowKind; }

    float width(int fontSize) const override {
        return (float)MeasureText(text.c_str(), fontSize) + (bold ? 1.0f : 0.0f) + (joined ? fontSize / 10.0f : 0.0f);
    }

    void draw(float x, float base, int fontSize, Color color, bool rightToLeft) const override {
        std::string shown = rightToLeft && flowKind == FLOW_NEUTRAL ? mirrored(text) : text;
        int left = (int)x;
        int top = (int)base - fontSize;
        if (italic) {
            static const float slant[16] = { 1, 0, 0, 0, -0.2f, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };   // x moves as y grows
            rlPushMatrix();
            rlTranslatef(x, base, 0.0f);   // slanted around its foot
            rlMultMatrixf(slant);
            left = 0;
            top = -fontSize;
        }
        DrawText(shown.c_str(), left, top, fontSize, color);
        if (bold) DrawText(shown.c_str(), left + 1, top, fontSize, color);
        if (italic) rlPopMatrix();
    }
};

#endif
