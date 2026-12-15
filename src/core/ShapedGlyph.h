#ifndef SHAPEDGLYPH_H
#define SHAPEDGLYPH_H

// One joined letter shape chosen by the shaping library (B3): which picture of the
// font to draw and where. Numbers are in font units (1000 = the letter size), so the
// same shaped word can be drawn at any size.
class ShapedGlyph {
private:
    int id;        // the glyph's number inside the font
    int advance;   // how far the pen moves to the right afterwards
    int offsetX;   // moved from the pen: right
    int offsetY;   // moved from the pen: up (Nastaliq letters step down along the word)

public:
    ShapedGlyph() : id(0), advance(0), offsetX(0), offsetY(0) {}
    ShapedGlyph(int glyphId, int penAdvance, int right, int up) : id(glyphId), advance(penAdvance), offsetX(right), offsetY(up) {}

    int getId() const { return id; }
    int getAdvance() const { return advance; }
    int getOffsetX() const { return offsetX; }
    int getOffsetY() const { return offsetY; }
};

#endif
