#ifndef AVATAR_H
#define AVATAR_H

#include <string>
#include "raylib.h"
#include "core/DrawContext.h"
#include "ui/widgets/Widget.h"

// A round avatar (A4): the account's picture, or the first letter of the name
// on a colour chosen from the name. Drawn by the same function as the avatars
// on posts and comments, so an avatar looks the same everywhere (always give it
// the username, as posts and comments do).
class Avatar : public Widget {
private:
    std::string name;
    const Texture2D* picture;   // not owned (ImageStore owns it); nullptr = show the letter

protected:
    int cursorShape() const override { return MOUSE_CURSOR_DEFAULT; }

    void drawWidget() const override {
        Vector2 center = { bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f };
        float radius = (bounds.width < bounds.height ? bounds.width : bounds.height) / 2.0f;
        DrawContext::drawAvatarCircle(name, picture, center, radius);
    }

public:
    explicit Avatar(const std::string& username = "") : name(username), picture(nullptr) {}

    Avatar& setName(const std::string& username) { name = username; return *this; }

    // Set every frame: a texture may be replaced while the screen is open.
    Avatar& setPicture(const Texture2D* texture) { picture = texture; return *this; }
};

#endif
