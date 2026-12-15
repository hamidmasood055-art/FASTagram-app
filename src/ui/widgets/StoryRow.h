#ifndef STORYROW_H
#define STORYROW_H

#include <string>
#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/Icons.h"
#include "core/TextureSource.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Account.h"
#include "models/Highlight.h"
#include "services/StoryManager.h"
#include "services/UserManager.h"
#include "ui/widgets/Widget.h"

// A row of circles with a name under each, scrolled sideways with the mouse wheel.
// Two uses, one class:
// - the story row above the home feed (S1): "Your story" first, then the people you
//   follow who have active stories. A coloured ring marks a person with a story you have
//   not seen; the row never remembers that: every frame it asks StoryManager::hasUnseen,
//   which asks each Story::isSeenBy. Your own circle has a ring while your story is active
//   and a small + when you have none.
// - the highlight circles of a profile (R5): one named circle per highlight, and on your
//   own page a "New" circle at the end.
// Like other widgets it only reports clicks; the screen opens the viewer or the forms.
class StoryRow : public Widget {
private:
    IdList ids;                     // accounts (story row) or highlights, in order (a copy)
    bool highlightMode;
    bool withNew;                   // highlights: a "New" circle after them
    const StoryManager* stories;    // not owned
    const UserManager* users;       // not owned
    const TextureSource* textures;  // not owned (avatars); may be nullptr
    int viewerId;
    Time now;
    float offset;                   // how far the row is scrolled to the left
    int clicked;
    bool newClicked;

    static const int CELL = 76;      // width of one circle with its name
    static const int RADIUS = 28;
    static const int FIRST = 8;      // space before the first circle

    int itemCount() const { return ids.size() + (withNew ? 1 : 0); }

    Rectangle cell(int index) const {
        return Rectangle{ bounds.x + FIRST + index * CELL - offset, bounds.y, (float)CELL, bounds.height };
    }

    Vector2 centre(Rectangle area) const { return Vector2{ area.x + CELL / 2.0f, area.y + 8.0f + RADIUS }; }

    float maxOffset() const {
        float extra = FIRST * 2.0f + itemCount() * CELL - bounds.width;
        return extra > 0.0f ? extra : 0.0f;
    }

    // A name cut to fit under a circle, with ".." at the end.
    static std::string fitted(const std::string& text, int width) {
        int size = Theme::FONT_SMALL - 2;
        if (MeasureText(text.c_str(), size) <= width) return text;
        std::string cut = text;
        while (!cut.empty() && MeasureText((cut + "..").c_str(), size) > width) cut.erase(cut.length() - 1);
        return cut + "..";
    }

    void drawName(Rectangle area, const std::string& text, Color ink) const {
        std::string shown = fitted(text, CELL - 6);
        int size = Theme::FONT_SMALL - 2;
        DrawText(shown.c_str(), (int)(area.x + (CELL - MeasureText(shown.c_str(), size)) / 2.0f),
                 (int)(area.y + 16.0f + 2 * RADIUS), size, ink);
    }

    void drawPerson(int index, Rectangle area) const {
        const Theme& theme = Theme::get();
        const Account* person = users->findById(ids[index]);
        if (person == nullptr) return;
        Vector2 middle = centre(area);
        bool own = person->getId() == viewerId;
        bool active = stories->hasActive(person->getId(), now);
        bool unseen = !own && stories->hasUnseen(person->getId(), viewerId, now);   // the stories answer (S1)
        if (unseen) DrawRing(middle, RADIUS + 2.0f, RADIUS + 5.0f, 0.0f, 360.0f, 48, theme.getAccent());
        else if (active) DrawRing(middle, RADIUS + 2.0f, RADIUS + 4.0f, 0.0f, 360.0f, 48, theme.getBorder());
        const Texture2D* picture = textures != nullptr && !person->getAvatar().empty() ? textures->find(person->getAvatar()) : nullptr;
        DrawContext::drawAvatarCircle(person->getUsername(), picture, middle, (float)RADIUS - 1.0f);
        if (own && !active) {   // nothing posted: a small + to add one
            Vector2 badge = { middle.x + RADIUS * 0.7f, middle.y + RADIUS * 0.7f };
            DrawCircleV(badge, 10.0f, theme.getWindow());
            DrawCircleV(badge, 8.0f, theme.getAccent());
            Icons::draw(ICON_PLUS, badge, 12.0f, WHITE, false);
        }
        drawName(area, own ? std::string("Your story") : person->getUsername(), unseen ? theme.getText() : theme.getMutedText());
    }

    void drawHighlight(int index, Rectangle area) const {
        const Theme& theme = Theme::get();
        Vector2 middle = centre(area);
        DrawRing(middle, RADIUS + 2.0f, RADIUS + 4.0f, 0.0f, 360.0f, 48, theme.getBorder());
        if (index >= ids.size()) {   // the "New" circle
            DrawCircleV(middle, (float)RADIUS - 1.0f, theme.getSurface());
            Icons::draw(ICON_PLUS, middle, 26.0f, theme.getText(), false);
            drawName(area, "New", theme.getText());
            return;
        }
        const Highlight* highlight = stories->findHighlight(ids[index]);
        if (highlight == nullptr) return;
        DrawContext::drawAvatarCircle(highlight->getName(), nullptr, middle, (float)RADIUS - 1.0f);   // its first letter
        drawName(area, highlight->getName(), theme.getText());
    }

protected:
    void drawWidget() const override {
        if (stories == nullptr || users == nullptr) return;
        BeginScissorMode((int)bounds.x, (int)bounds.y, (int)bounds.width, (int)bounds.height);
        for (int i = 0; i < itemCount(); i++) {
            Rectangle area = cell(i);
            if (area.x + area.width < bounds.x || area.x > bounds.x + bounds.width) continue;   // only what can be seen
            if (highlightMode) drawHighlight(i, area);
            else drawPerson(i, area);
        }
        EndScissorMode();
    }

public:
    StoryRow()
        : highlightMode(false), withNew(false), stories(nullptr), users(nullptr), textures(nullptr), viewerId(0),
          offset(0.0f), clicked(0), newClicked(false) {}

    // The story row (S1), set every frame: "Your story", then StoryManager::ownersWithStories.
    StoryRow& showPeople(const StoryManager& storyManager, const UserManager& people, const TextureSource* pictures,
                         int viewer, const Time& current) {
        ids.clear();
        ids.add(viewer);
        IdList others = storyManager.ownersWithStories(viewer, current);
        for (int i = 0; i < others.size(); i++) ids.add(others[i]);
        highlightMode = false;
        withNew = false;
        stories = &storyManager;
        users = &people;
        textures = pictures;
        viewerId = viewer;
        now = current;
        return *this;
    }

    // A profile's highlight circles (R5), set every frame; withNewCircle on your own page.
    StoryRow& showHighlights(const StoryManager& storyManager, const UserManager& people, int ownerId, bool withNewCircle) {
        ids = storyManager.highlightsOf(ownerId);
        highlightMode = true;
        withNew = withNewCircle;
        stories = &storyManager;
        users = &people;
        textures = nullptr;
        viewerId = 0;
        now = Time::now();
        return *this;
    }

    int size() const { return ids.size(); }
    int clickedId() const { return clicked; }        // an account (story row) or a highlight
    bool wasNewClicked() const { return newClicked; }  // the "New" highlight circle

    void update() override {
        Widget::update();
        clicked = 0;
        newClicked = false;
        if (offset > maxOffset()) offset = maxOffset();
        if (!isHovered()) return;
        offset -= GetMouseWheelMove() * CELL;
        if (offset < 0.0f) offset = 0.0f;
        if (offset > maxOffset()) offset = maxOffset();
        if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < itemCount(); i++) {
            Vector2 middle = centre(cell(i));
            if (!CheckCollisionPointCircle(mouse, middle, (float)RADIUS + 4.0f)) continue;
            if (i < ids.size()) clicked = ids[i];
            else newClicked = true;
        }
    }
};

#endif
