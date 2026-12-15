#ifndef EMOJIPIECE_H
#define EMOJIPIECE_H

#include "core/EmojiSheet.h"
#include "core/TextPiece.h"

// One colour emoji inside a text (B4): a small picture from the sprite sheet, as tall as the line.
class EmojiPiece : public TextPiece {
private:
    int index;   // its number in the EmojiSheet

public:
    EmojiPiece(int tokenIndex, int emoji) : TextPiece(tokenIndex), index(emoji) {}

    PieceFlow flow() const override { return FLOW_NEUTRAL; }
    float width(int fontSize) const override { return fontSize + 6.0f; }

    void draw(float x, float base, int fontSize, Color color, bool rightToLeft) const override {
        (void)rightToLeft;
        float side = fontSize + 4.0f;
        EmojiSheet::get().draw(index, Rectangle{ x + 1.0f, base - fontSize - 2.0f, side, side }, color.a);
    }
};

#endif
