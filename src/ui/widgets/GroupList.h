#ifndef GROUPLIST_H
#define GROUPLIST_H

#include "raylib.h"
#include "core/DrawContext.h"
#include "core/IdList.h"
#include "core/Time.h"
#include "models/StudyGroup.h"
#include "services/GroupManager.h"
#include "services/UserManager.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Widget.h"

// The study groups a person is in (X6): one row per group, each drawn by the group
// itself (StudyGroup::draw). After update(), clickedId() is the group clicked (0 = none).
class GroupList : public Widget {
private:
    ScrollView scroll;
    IdList ids;                     // the groups shown (a copy)
    const GroupManager* groups;     // not owned
    const UserManager* users;       // not owned
    int viewerId;
    int clicked;

    Rectangle rowRect(int index) const {
        return Rectangle{ bounds.x, bounds.y + index * StudyGroup::ROW - scroll.getOffset(), bounds.width, (float)StudyGroup::ROW };
    }

    int rowAt(Vector2 point) const {
        if (!CheckCollisionPointRec(point, bounds)) return -1;
        for (int i = 0; i < ids.size(); i++)
            if (CheckCollisionPointRec(point, rowRect(i))) return i;
        return -1;
    }

protected:
    int cursorShape() const override {
        return rowAt(GetMousePosition()) >= 0 ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT;
    }

    void drawWidget() const override {
        if (groups == nullptr || users == nullptr) return;
        scroll.begin();
        int hovered = rowAt(GetMousePosition());
        for (int i = 0; i < ids.size(); i++) {
            Rectangle row = rowRect(i);
            if (row.y + row.height < bounds.y || row.y > bounds.y + bounds.height) continue;   // only rows that can be seen
            const StudyGroup* group = groups->findStudyGroup(ids[i]);
            if (group == nullptr) continue;
            if (i == hovered) DrawRectangleRec(row, Fade(Theme::get().getAccent(), 0.06f));
            group->draw(DrawContext(row, viewerId, Time::now(), *users));
        }
        scroll.end();
        scroll.draw();
    }

public:
    GroupList() : groups(nullptr), users(nullptr), viewerId(0), clicked(0) {}

    // Set every frame: the list may change while it is shown.
    GroupList& show(const IdList& groupIds, const GroupManager& groupManager, const UserManager& people, int viewer) {
        ids = groupIds;
        groups = &groupManager;
        users = &people;
        viewerId = viewer;
        return *this;
    }

    int size() const { return ids.size(); }
    int clickedId() const { return clicked; }

    void update() override {
        Widget::update();
        scroll.setBounds(bounds);
        scroll.setContentHeight((float)(ids.size() * StudyGroup::ROW));
        scroll.update();
        clicked = 0;
        if (!enabled || !IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        int index = rowAt(GetMousePosition());
        if (index >= 0) clicked = ids[index];
    }
};

#endif
