#ifndef SPACEPIECE_H
#define SPACEPIECE_H

#include "raylib.h"
#include "core/TextPiece.h"

// One space between words, or a typed line break (B8). Draws nothing.
class SpacePiece : public TextPiece {
private:
    bool lineBreak;

public:
    SpacePiece(int tokenIndex, bool newLine) : TextPiece(tokenIndex), lineBreak(newLine) {}

    PieceFlow flow() const override { return FLOW_NEUTRAL; }
    float width(int fontSize) const override { return lineBreak ? 0.0f : (float)MeasureText(" ", fontSize); }
    void draw(float x, float base, int fontSize, Color color, bool rightToLeft) const override {
        (void)x;
        (void)base;
        (void)fontSize;
        (void)color;
        (void)rightToLeft;
    }
    bool isSpace() const override { return true; }
    bool endsLine() const override { return lineBreak; }
};

#endif
