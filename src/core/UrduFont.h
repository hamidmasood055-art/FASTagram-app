#ifndef URDUFONT_H
#define URDUFONT_H

#include <cstring>
#include <string>
#include "raylib.h"
#include "rlgl.h"
#include "external/stb_truetype.h"
#include "kb_text_shape/kb_text_shape.h"
#include "core/FileException.h"
#include "core/ShapedGlyph.h"

// B3: the program's one Urdu font (Noto Nastaliq Urdu), reached through get() like Theme.
// Two libraries do the parts raylib cannot:
//   kb_text_shape chooses the joined shape of every letter of a word and its place (shape),
//   stb_truetype turns one shape into pixels (it comes with raylib).
// Each shape is painted once per size into one big texture (the atlas) and drawn from there.
// The font's bytes come from FileManager. The atlas needs the window: unload() before it closes.
class UrduFont {
private:
    // Where one painted shape is in the atlas, and how far from the pen it is drawn.
    struct GlyphPicture {
        int id;
        int size;          // letter size in atlas pixels
        Rectangle source;
        int left;
        int top;
    };

    static const int ATLAS = 1024;
    static const int SHARP = 2;       // painted twice as large as drawn, so it stays smooth between pixels
    static const int BORDER = 1;      // empty pixels around a shape
    static const int MAX_WORD = 400;  // glyphs of one word

    std::string shaperBytes;          // the font file, kept as long as the two libraries use it
    std::string painterBytes;
    kbts_shape_context* shaper;       // owned
    stbtt_fontinfo painter;
    int unitsPerEm;
    bool loaded;

    Texture2D atlas;
    bool atlasReady;
    GlyphPicture* pictures;           // owned array (made when the first shape is painted)
    int pictureCount;
    int pictureCapacity;
    int nextX;                        // the next free place in the atlas, filled in rows
    int nextY;
    int rowHeight;

    UrduFont()
        : shaper(nullptr), unitsPerEm(1000), loaded(false), atlas{ 0, 0, 0, 0, 0 }, atlasReady(false),
          pictures(nullptr), pictureCount(0), pictureCapacity(0), nextX(0), nextY(0), rowHeight(0) {
        std::memset(&painter, 0, sizeof(painter));
    }

    ~UrduFont() {
        if (shaper != nullptr) kbts_DestroyShapeContext(shaper);
        delete[] pictures;
    }

    void startAtlas() {
        Image empty = GenImageColor(ATLAS, ATLAS, BLANK);
        atlas = LoadTextureFromImage(empty);
        UnloadImage(empty);
        SetTextureFilter(atlas, TEXTURE_FILTER_BILINEAR);
        atlasReady = true;
    }

    void addPicture(const GlyphPicture& picture) {
        if (pictureCount == pictureCapacity) {
            int newCapacity = pictureCapacity == 0 ? 64 : pictureCapacity * 2;
            GlyphPicture* bigger = new GlyphPicture[newCapacity];
            for (int i = 0; i < pictureCount; i++) bigger[i] = pictures[i];
            delete[] pictures;
            pictures = bigger;
            pictureCapacity = newCapacity;
        }
        pictures[pictureCount] = picture;
        pictureCount++;
    }

    // Finds a shape in the atlas, or paints it there the first time.
    GlyphPicture pictureOf(int id, int size) {
        for (int i = 0; i < pictureCount; i++)
            if (pictures[i].id == id && pictures[i].size == size) return pictures[i];

        float scale = stbtt_ScaleForMappingEmToPixels(&painter, (float)size);
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        stbtt_GetGlyphBitmapBox(&painter, id, scale, scale, &x0, &y0, &x1, &y1);
        GlyphPicture picture = { id, size, Rectangle{ 0, 0, 0, 0 }, x0 - BORDER, y0 - BORDER };
        int width = x1 - x0 + 2 * BORDER;
        int height = y1 - y0 + 2 * BORDER;
        if (x1 > x0 && y1 > y0 && width <= ATLAS && height <= ATLAS) {
            if (nextX + width > ATLAS) {   // a new row
                nextX = 0;
                nextY += rowHeight;
                rowHeight = 0;
            }
            if (nextY + height > ATLAS) {   // full: draw what still uses it, then start again
                rlDrawRenderBatchActive();
                pictureCount = 0;
                nextX = nextY = rowHeight = 0;
            }
            unsigned char* grey = new unsigned char[width * height];
            std::memset(grey, 0, width * height);
            stbtt_MakeGlyphBitmap(&painter, grey + BORDER * width + BORDER, x1 - x0, y1 - y0, width, scale, scale, id);
            unsigned char* pixels = new unsigned char[width * height * 4];   // white, as see-through as the grey says
            for (int i = 0; i < width * height; i++) {
                pixels[i * 4] = pixels[i * 4 + 1] = pixels[i * 4 + 2] = 255;
                pixels[i * 4 + 3] = grey[i];
            }
            picture.source = Rectangle{ (float)nextX, (float)nextY, (float)width, (float)height };
            UpdateTextureRec(atlas, picture.source, pixels);
            delete[] pixels;
            delete[] grey;
            nextX += width;
            if (height > rowHeight) rowHeight = height;
        }
        addPicture(picture);
        return picture;
    }

public:
    UrduFont(const UrduFont&) = delete;
    UrduFont& operator=(const UrduFont&) = delete;

    static UrduFont& get() {
        static UrduFont instance;   // created once, on first use
        return instance;
    }

    // The bytes of a .ttf file. Needs no window. Throws if it is not a usable font.
    void load(const std::string& fontBytes) {
        if (loaded) return;
        shaperBytes = fontBytes;
        painterBytes = fontBytes;
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(painterBytes.data());
        int start = fontBytes.length() < 12 ? -1 : stbtt_GetFontOffsetForIndex(bytes, 0);   // -1: not a font
        if (start < 0 || stbtt_InitFont(&painter, bytes, start) == 0)
            throw FileException("the Urdu font is not a font file");
        shaper = kbts_CreateShapeContext(nullptr, nullptr);
        kbts_font* font = shaper == nullptr ? nullptr
                        : kbts_ShapePushFontFromMemory(shaper, &shaperBytes[0], (int)shaperBytes.length(), 0);
        if (font == nullptr) {
            if (shaper != nullptr) kbts_DestroyShapeContext(shaper);
            shaper = nullptr;
            throw FileException("the Urdu font could not be read");
        }
        kbts_font_info2_1 info;
        info.Base.Size = sizeof(info);
        kbts_GetFontInfo2(font, &info.Base);
        unitsPerEm = info.UnitsPerEm > 0 ? info.UnitsPerEm : 1000;
        loaded = true;
    }

    bool isLoaded() const { return loaded; }

    // The graphics memory is given back; must be called while the window is open.
    void unload() {
        if (atlasReady) UnloadTexture(atlas);
        atlasReady = false;
        pictureCount = 0;
        nextX = nextY = rowHeight = 0;
    }

    // Joins the letters of one word. Returns a new[] array (the caller deletes it) in the
    // order the shapes are drawn, left to right; nullptr and count 0 without a font.
    // (The library keeps the digits of a number in their own left-to-right order.)
    ShapedGlyph* shape(const std::string& word, int& count) {
        count = 0;
        if (!loaded || word.empty()) return nullptr;
        ShapedGlyph* all = new ShapedGlyph[MAX_WORD];
        kbts_ShapeBegin(shaper, KBTS_DIRECTION_RTL, KBTS_LANGUAGE_URDU);
        kbts_ShapeUtf8(shaper, word.c_str(), (int)word.length(), KBTS_USER_ID_GENERATION_MODE_CODEPOINT_INDEX);
        kbts_ShapeEnd(shaper);
        kbts_run run;
        while (kbts_ShapeRun(shaper, &run)) {
            kbts_glyph* glyph = nullptr;
            while (kbts_GlyphIteratorNext(&run.Glyphs, &glyph)) {
                if (count == MAX_WORD) continue;
                all[count] = ShapedGlyph(glyph->Id, glyph->AdvanceX, glyph->OffsetX, glyph->OffsetY);
                count++;
            }
        }
        return all;
    }

    // Font units to pixels for letters of this size.
    float toPixels(int fontUnits, float letterSize) const { return fontUnits * letterSize / unitsPerEm; }

    // Draws one shape with the pen at x on the line baselineY.
    void drawGlyph(const ShapedGlyph& glyph, float x, float baselineY, float letterSize, Color color) {
        if (!loaded) return;
        if (!atlasReady) startAtlas();
        GlyphPicture picture = pictureOf(glyph.getId(), (int)(letterSize * SHARP + 0.5f));
        if (picture.source.width <= 0.0f) return;   // an invisible shape
        float shrink = 1.0f / SHARP;
        Rectangle target = { x + toPixels(glyph.getOffsetX(), letterSize) + picture.left * shrink,
                             baselineY - toPixels(glyph.getOffsetY(), letterSize) + picture.top * shrink,
                             picture.source.width * shrink, picture.source.height * shrink };
        DrawTexturePro(atlas, picture.source, target, Vector2{ 0, 0 }, 0.0f, color);
    }
};

#endif
