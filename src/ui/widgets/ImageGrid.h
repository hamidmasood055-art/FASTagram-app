#ifndef IMAGEGRID_H
#define IMAGEGRID_H

#include "core/DrawContext.h"
#include "core/Icons.h"
#include "core/NameSource.h"
#include "core/TextureSource.h"
#include "core/Time.h"
#include "services/Feed.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// A three-column grid of square tiles (F2, Explore). Each tile is the same
// virtual draw() as the home feed, given a compact context, so there is only
// one drawing path for posts. After update(), clickedPostId() (0 = none).
// Tiles the feed pinned in front (a profile's pinned posts, P9) show a pin.
// rightClickedId() = a tile right-clicked (I6: the screen opens its menu there).
class ImageGrid : public Widget {
private:
    ScrollView scroll;
    const Feed* feed;          // not owned
    const NameSource* names;   // not owned
    const TextureSource* textures;   // not owned (may be nullptr)
    int viewerId;
    int clicked;
    int rightClicked;

    static const int COLUMNS = 3;
    static const int GAP = 3;

    float tileSize() const { return (bounds.width - (COLUMNS - 1) * GAP) / COLUMNS; }

    Rectangle tileRect(int index) const {
        float side = tileSize();
        int row = index / COLUMNS;
        int col = index % COLUMNS;
        return Rectangle{ bounds.x + col * (side + GAP), bounds.y + row * (side + GAP) - scroll.getOffset(), side, side };
    }

    float totalHeight() const {
        if (feed == nullptr || feed->size() == 0) return 0.0f;
        int rows = (feed->size() + COLUMNS - 1) / COLUMNS;
        return rows * (tileSize() + GAP);
    }

    int tileAt(Vector2 point) const {
        if (feed == nullptr || !CheckCollisionPointRec(point, bounds)) return -1;
        for (int i = 0; i < feed->size(); i++)
            if (CheckCollisionPointRec(point, tileRect(i))) return i;
        return -1;
    }

protected:
    int cursorShape() const override {
        return tileAt(GetMousePosition()) >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
    }

    void drawWidget() const override {
        if (feed == nullptr || names == nullptr) return;
        Time now = Time::now();
        int hovered = tileAt(GetMousePosition());
        for (int i = 0; i < feed->size(); i++) {
            Rectangle tile = tileRect(i);
            if (tile.y + tile.height < bounds.y || tile.y > bounds.y + bounds.height) continue;
            // clip to the part of the tile inside the grid (raylib clipping does not nest)
            float top = tile.y < bounds.y ? bounds.y : tile.y;
            float bottom = tile.y + tile.height > bounds.y + bounds.height ? bounds.y + bounds.height : tile.y + tile.height;
            BeginScissorMode((int)tile.x, (int)top, (int)tile.width, (int)(bottom - top));
            (*feed)[i].draw(DrawContext(tile, viewerId, now, *names, textures, false, true));
            if (i < feed->getPinnedCount()) {
                Vector2 spot = { tile.x + tile.width - 16.0f, tile.y + 16.0f };
                DrawCircleV(spot, 12.0f, Fade(BLACK, 0.45f));
                Icons::draw(ICON_PIN, spot, 16.0f, WHITE);
            }
            if (i == hovered) DrawRectangleRec(tile, Fade(WHITE, 0.15f));
            EndScissorMode();
        }
        scroll.draw();
    }

public:
    ImageGrid() : feed(nullptr), names(nullptr), textures(nullptr), viewerId(0), clicked(0), rightClicked(0) {}

    ImageGrid& show(const Feed& postsToShow, const NameSource& nameSource, int viewer, const TextureSource* pictures) {
        feed = &postsToShow;
        names = &nameSource;
        textures = pictures;
        viewerId = viewer;
        return *this;
    }

    int clickedPostId() const { return clicked; }
    int rightClickedId() const { return rightClicked; }

    void update() override {
        Widget::update();
        scroll.setBounds(bounds);
        scroll.setContentHeight(totalHeight());
        scroll.update();
        clicked = 0;
        rightClicked = 0;
        if (enabled && IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) {   // I6
            int index = tileAt(GetMousePosition());
            if (index >= 0) rightClicked = (*feed)[index].getId();
        }
        if (enabled && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            int index = tileAt(GetMousePosition());
            if (index >= 0) clicked = (*feed)[index].getId();
        }
    }
};

#endif
