#ifndef TEXTPIECE_H
#define TEXTPIECE_H

#include "raylib.h"

// How a piece flows inside a line: left to right, right to left, a number (left to right
// even inside Urdu), or neutral (spaces, punctuation, emoji: they follow their neighbours).
enum PieceFlow { FLOW_LEFT_TO_RIGHT, FLOW_RIGHT_TO_LEFT, FLOW_NUMBER, FLOW_NEUTRAL };

// One small part of a laid-out text (B8): a word, an Urdu word, an emoji or a gap.
// TextLayout places pieces in lines without knowing which kind each one is; every kind
// measures and draws itself. token = the TextParser token it came from (for clicks and colour).
class TextPiece {
private:
    int token;

public:
    explicit TextPiece(int tokenIndex) : token(tokenIndex) {}
    virtual ~TextPiece() {}

    TextPiece(const TextPiece&) = delete;
    TextPiece& operator=(const TextPiece&) = delete;

    int getToken() const { return token; }

    virtual PieceFlow flow() const = 0;
    virtual float width(int fontSize) const = 0;

    // Room it needs above and below the line's base (the bottom of ordinary letters' box).
    virtual float above(int fontSize) const { return (float)fontSize; }
    virtual float below(int fontSize) const {
        (void)fontSize;
        return 6.0f;
    }

    // Draws it with its left edge at x. rightToLeft: it stands in right-to-left text.
    virtual void draw(float x, float base, int fontSize, Color color, bool rightToLeft) const = 0;

    virtual bool isSpace() const { return false; }     // lines may break here
    virtual bool endsLine() const { return false; }    // a typed line break
};

#endif
