#ifndef EMOJISHEET_H
#define EMOJISHEET_H

#include <sstream>
#include <string>
#include "raylib.h"
#include "core/FileException.h"
#include "core/Picture.h"

// B4: the program's one emoji sprite sheet (Twemoji), reached through get() like Theme.
// resources/emoji/twemoji_32.png holds small colour pictures in a grid; emoji.txt says which
// characters each one is ("1F600 33 27" = that character, column 33, row 27; an emoji made of
// several characters, like a flag, is written with dashes). The lines are sorted, so a search
// halves the list each time. The files come through FileManager.
// The texture needs the window: unload() before it closes.
class EmojiSheet {
private:
    static const int CELL = 34;     // each picture is 32 pixels with a 1 pixel border
    static const int MAX_EMOJI = 8000;

    std::string* keys;   // owned arrays (made by loadIndex), kept side by side: the emoji as UTF-8 text, its column and row
    int* columns;
    int* rows;
    int count;
    int longestKey;      // bytes
    Texture2D texture;
    bool textureReady;

    EmojiSheet()
        : keys(nullptr), columns(nullptr), rows(nullptr), count(0), longestKey(0),
          texture{ 0, 0, 0, 0, 0 }, textureReady(false) {}

    ~EmojiSheet() {
        delete[] keys;
        delete[] columns;
        delete[] rows;
    }

    // "1F1F5-1F1F0" -> the text itself.
    static std::string toText(const std::string& code) {
        std::istringstream parts(code);
        std::string part;
        std::string text = "";
        while (std::getline(parts, part, '-')) {
            int character = 0;
            std::istringstream hex(part);
            if (!(hex >> std::hex >> character) || character <= 0 || character > 0x10FFFF)
                throw FileException("emoji.txt has a bad character: " + code);
            int bytes = 0;
            const char* utf8 = CodepointToUTF8(character, &bytes);
            text.append(utf8, bytes);
        }
        return text;
    }

    int indexOf(const std::string& key) const {
        int low = 0;
        int high = count - 1;
        while (low <= high) {
            int middle = (low + high) / 2;
            if (keys[middle] == key) return middle;
            if (keys[middle] < key) low = middle + 1;
            else high = middle - 1;
        }
        return -1;
    }

public:
    EmojiSheet(const EmojiSheet&) = delete;
    EmojiSheet& operator=(const EmojiSheet&) = delete;

    static EmojiSheet& get() {
        static EmojiSheet instance;   // created once, on first use
        return instance;
    }

    // The text of emoji.txt. Needs no window. Throws (and keeps no emoji) if a line is wrong.
    void loadIndex(const std::string& text) {
        if (keys == nullptr) {
            keys = new std::string[MAX_EMOJI];
            columns = new int[MAX_EMOJI];
            rows = new int[MAX_EMOJI];
        }
        count = 0;
        longestKey = 0;
        std::istringstream lines(text);
        std::string code;
        int column = 0;
        int row = 0;
        int read = 0;
        while (read < MAX_EMOJI && lines >> code >> column >> row) {
            keys[read] = toText(code);
            columns[read] = column;
            rows[read] = row;
            if (read > 0 && !(keys[read - 1] < keys[read])) throw FileException("emoji.txt is not sorted at " + code);
            if ((int)keys[read].length() > longestKey) longestKey = (int)keys[read].length();
            read++;
        }
        if (!lines.eof() || read == 0) throw FileException("emoji.txt is damaged");
        count = read;
    }

    void loadPicture(const Picture& sheet) {
        unload();
        Image image = sheet.toImage();
        texture = LoadTextureFromImage(image);
        UnloadImage(image);
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        textureReady = true;
    }

    void unload() {
        if (textureReady) UnloadTexture(texture);
        textureReady = false;
    }

    int size() const { return count; }

    // The longest emoji that starts at this byte of the text (so a flag wins over its first
    // half): its number, with its length in bytes; -1 when there is none.
    int find(const std::string& text, int at, int& bytes) const {
        bytes = 0;
        unsigned char first = (unsigned char)text[at];
        bool keycap = at + 1 < (int)text.length() && (unsigned char)text[at + 1] >= 0xE2;   // "1" + a keycap sign
        if (first < 0x80 && !keycap) return -1;   // ordinary letters are never emoji
        int limit = (int)text.length() - at;
        if (limit > longestKey) limit = longestKey;
        for (int length = limit; length > 0; length--) {
            int found = indexOf(text.substr(at, length));
            if (found >= 0) {
                bytes = length;
                return found;
            }
        }
        return -1;
    }

    // alpha: 0..255, so it can be drawn faded like the text around it.
    void draw(int index, Rectangle where, unsigned char alpha) const {
        if (index < 0 || index >= count) return;
        if (!textureReady) {
            DrawRectangleRec(where, LIGHTGRAY);
            return;
        }
        Rectangle source = { (float)(columns[index] * CELL + 1), (float)(rows[index] * CELL + 1), CELL - 2.0f, CELL - 2.0f };
        DrawTexturePro(texture, source, where, Vector2{ 0, 0 }, 0.0f, Color{ 255, 255, 255, alpha });
    }
};

#endif
