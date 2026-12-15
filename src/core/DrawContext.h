#ifndef DRAWCONTEXT_H
#define DRAWCONTEXT_H

#include <string>
#include "raylib.h"
#include "core/NameSource.h"
#include "core/PostLookup.h"
#include "core/Theme.h"
#include "core/TextureSource.h"
#include "core/Time.h"

// Everything a model needs to draw itself (README: "simpler accepted design"):
// where to draw, who is looking, the current time, names and pictures.
// The model only reads its own data; it never includes a ui header.
class DrawContext {
private:
    Rectangle area;                 // x, y and width are used; the model decides its height
    int viewerId;
    Time now;
    const NameSource& names;
    const TextureSource* textures;  // may be nullptr: pictures then show as grey panels
    bool hideLikeCounts;            // calm mode (X9)
    bool compact;                   // grid tile (F2): draw only the body, filling a square
    float opening;                  // X7: 0..1 while a time capsule opens, 1 = no animation
    const PostLookup* posts;        // I4: shared posts ask about their post; may be nullptr

public:
    DrawContext(Rectangle where, int viewer, const Time& current, const NameSource& nameSource,
                const TextureSource* pictures = nullptr, bool hideLikes = false, bool asTile = false)
        : area(where), viewerId(viewer), now(current), names(nameSource), textures(pictures), hideLikeCounts(hideLikes),
          compact(asTile), opening(1.0f), posts(nullptr) {}

    // I4: who answers questions about shared posts (chained like setOpening).
    DrawContext& setPosts(const PostLookup* lookup) {
        posts = lookup;
        return *this;
    }

    // I4: false when there is no lookup, the post is gone, or the viewer may not see it.
    bool lookUpPost(int postId, int& authorId, std::string& caption, std::string& image) const {
        return posts != nullptr && posts->lookUpPost(postId, viewerId, authorId, caption, image);
    }

    // How far a time capsule's opening animation has gone (X7); chained: DrawContext(...).setOpening(0.4f).
    DrawContext& setOpening(float progress) {
        opening = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);
        return *this;
    }

    Rectangle getArea() const { return area; }
    int getViewerId() const { return viewerId; }
    const Time& getNow() const { return now; }
    bool hidesLikeCounts() const { return hideLikeCounts; }
    bool isCompact() const { return compact; }
    float getOpening() const { return opening; }

    std::string nameOf(int accountId) const { return names.nameOf(accountId); }

    const Texture2D* texture(const std::string& imageName) const {
        return textures == nullptr ? nullptr : textures->find(imageName);
    }

    // A picture by file name, its middle square filling `where`; a grey panel with
    // the name when it is not loaded (handbook drawings do the same). Posts and chat photos use it.
    void drawPicture(const std::string& imageName, Rectangle where) const {
        const Texture2D* picture = texture(imageName);
        if (picture != nullptr && picture->width > 0) {
            float side = (float)(picture->width < picture->height ? picture->width : picture->height);
            Rectangle source = { (picture->width - side) / 2.0f, (picture->height - side) / 2.0f, side, side };
            DrawTexturePro(*picture, source, where, Vector2{ 0, 0 }, 0.0f, WHITE);
            return;
        }
        const Theme& theme = Theme::get();
        DrawRectangleRec(where, theme.isDark() ? Color{ 52, 52, 58, 255 } : Color{ 214, 214, 220, 255 });
        int width = MeasureText(imageName.c_str(), Theme::FONT_SMALL);
        DrawText(imageName.c_str(), (int)(where.x + (where.width - width) / 2.0f), (int)(where.y + where.height / 2.0f - 7.0f),
                 Theme::FONT_SMALL, theme.getMutedText());
    }

    // B1: the "play" triangle over the cover of a video that is not playing.
    static void drawPlaySign(Rectangle where) {
        Vector2 middle = { where.x + where.width / 2.0f, where.y + where.height / 2.0f };
        float size = where.width < 200.0f ? 14.0f : 26.0f;
        DrawCircleV(middle, size * 1.4f, Fade(BLACK, 0.5f));
        DrawTriangle(Vector2{ middle.x - size * 0.45f, middle.y - size * 0.7f }, Vector2{ middle.x - size * 0.45f, middle.y + size * 0.7f },
                     Vector2{ middle.x + size * 0.75f, middle.y }, WHITE);
    }

    // A round avatar for an account: its picture if it has one, else its initial (A4).
    void drawAvatar(int accountId, Vector2 center, float radius) const {
        std::string picture = names.avatarOf(accountId);
        drawAvatarCircle(names.nameOf(accountId), picture.empty() ? nullptr : texture(picture), center, radius);
    }

    // The one way an avatar is drawn (posts, comments, the Avatar widget): the picture
    // (already cut round by ImageStore), or the first letter on a colour chosen from the name.
    static void drawAvatarCircle(const std::string& name, const Texture2D* picture, Vector2 center, float radius) {
        if (picture != nullptr) {
            Rectangle source = { 0, 0, (float)picture->width, (float)picture->height };
            Rectangle target = { center.x - radius, center.y - radius, 2 * radius, 2 * radius };
            DrawTexturePro(*picture, source, target, Vector2{ 0, 0 }, 0.0f, WHITE);
            return;
        }
        static const Color palette[6] = {
            Color{ 230, 126, 34, 255 }, Color{ 41, 128, 185, 255 }, Color{ 39, 174, 96, 255 },
            Color{ 142, 68, 173, 255 }, Color{ 192, 57, 43, 255 }, Color{ 22, 160, 133, 255 }
        };
        int sum = 0;
        for (int i = 0; i < (int)name.length(); i++) sum += (unsigned char)name[i];
        DrawCircleV(center, radius, palette[sum % 6]);
        std::string letter = name.empty() ? "?" : name.substr(0, 1);
        if (letter[0] >= 'a' && letter[0] <= 'z') letter[0] = (char)(letter[0] - 'a' + 'A');
        int fontSize = (int)(radius * 1.1f);
        DrawText(letter.c_str(), (int)(center.x - MeasureText(letter.c_str(), fontSize) / 2.0f),
                 (int)(center.y - fontSize / 2.0f), fontSize, WHITE);
    }

    // The same context for another rectangle.
    DrawContext movedTo(Rectangle where) const {
        return DrawContext(where, viewerId, now, names, textures, hideLikeCounts, compact);
    }
};

#endif
