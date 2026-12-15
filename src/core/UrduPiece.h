#ifndef URDUPIECE_H
#define URDUPIECE_H

#include <string>
#include "raylib.h"
#include "core/ShapedGlyph.h"
#include "core/TextPiece.h"
#include "core/UrduFont.h"

// An Urdu word (or a number written with Urdu digits) inside a text (B3). The letters are
// joined once, when the piece is made; drawing only walks the joined shapes.
// Owns the array of shapes; pieces are never copied.
class UrduPiece : public TextPiece {
private:
    std::string text;       // as written, for a program started without the font
    ShapedGlyph* glyphs;    // owned: new[] by UrduFont::shape, delete[] here (nullptr without a font)
    int count;
    bool number;
    bool bold;

    // Nastaliq letters are small for their size and hang high above the line, so they are
    // drawn larger than the ordinary font and the line gets more room.
    static float letterSize(int fontSize) { return fontSize * 1.35f; }
    static float lift(int fontSize) { return fontSize * 0.2f; }   // ordinary letters stand this much above the base

public:
    UrduPiece(int tokenIndex, const std::string& word, bool isNumber, bool isBold)
        : TextPiece(tokenIndex), text(word), glyphs(nullptr), count(0), number(isNumber), bold(isBold) {
        glyphs = UrduFont::get().shape(word, count);
    }

    ~UrduPiece() { delete[] glyphs; }

    int glyphCount() const { return count; }

    PieceFlow flow() const override { return number ? FLOW_NUMBER : FLOW_RIGHT_TO_LEFT; }

    float width(int fontSize) const override {
        if (count == 0) return (float)MeasureText(text.c_str(), fontSize);
        int units = 0;
        for (int i = 0; i < count; i++) units += glyphs[i].getAdvance();
        return UrduFont::get().toPixels(units, letterSize(fontSize)) + (bold ? 1.0f : 0.0f);
    }

    float above(int fontSize) const override { return count == 0 ? (float)fontSize : letterSize(fontSize) * 1.7f + lift(fontSize); }
    float below(int fontSize) const override { return count == 0 ? 6.0f : letterSize(fontSize) * 0.6f - lift(fontSize) + 2.0f; }

    void draw(float x, float base, int fontSize, Color color, bool rightToLeft) const override {
        (void)rightToLeft;
        if (count == 0) {
            DrawText(text.c_str(), (int)x, (int)base - fontSize, fontSize, color);
            return;
        }
        float size = letterSize(fontSize);
        float baseline = base - lift(fontSize);
        for (int pass = 0; pass < (bold ? 2 : 1); pass++) {   // bold: drawn twice, slightly apart
            float pen = x + pass * 0.8f;
            for (int i = 0; i < count; i++) {
                UrduFont::get().drawGlyph(glyphs[i], pen, baseline, size, color);
                pen += UrduFont::get().toPixels(glyphs[i].getAdvance(), size);
            }
        }
    }
};

#endif
