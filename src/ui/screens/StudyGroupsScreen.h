#ifndef STUDYGROUPSSCREEN_H
#define STUDYGROUPSSCREEN_H

#include "core/ValidationException.h"
#include "models/StudyGroup.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyGroupScreen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/GroupList.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/TextBox.h"

// Your study groups (X6), opened from your profile: one row per group (drawn by the
// group itself), and a box to start a new one, which makes you its owner.
// A row opens the group.
class StudyGroupsScreen : public Screen {
private:
    TextBox nameBox;
    Button createButton;
    GroupList list;

    static const int TOP = 68;

public:
    explicit StudyGroupsScreen(AppContext& appContext)
        : Screen(appContext), nameBox("New group name", StudyGroup::MAX_NAME), createButton("Create") {
        createButton.setTooltip("Start a private study group; you will be its owner");
    }

    std::string title() const override { return "Study groups"; }

    void update(Rectangle area) override {
        int me = context.session().currentUserId();
        nameBox.setBounds(Rectangle{ area.x + 16.0f, area.y + 12.0f, area.width - 32.0f - 98.0f, 44.0f });
        createButton.setBounds(Rectangle{ area.x + area.width - 16.0f - 90.0f, area.y + 12.0f, 90.0f, 44.0f });
        nameBox.update();
        createButton.update();
        list.setBounds(Rectangle{ area.x, area.y + TOP, area.width, area.height - TOP });
        list.show(context.groups().studyGroupsOf(me), context.groups(), context.users(), me).update();

        if (createButton.wasClicked() || nameBox.wasSubmitted()) {
            try {
                int group = context.groups().createStudyGroup(me, nameBox.getText());
                nameBox.clear();
                context.screens().push(new StudyGroupScreen(context, group));
            } catch (const ValidationException& e) {
                context.screens().showToast(e.what());
            }
        }
        if (list.clickedId() != 0) context.screens().push(new StudyGroupScreen(context, list.clickedId()));
    }

    void draw(Rectangle area) const override {
        nameBox.draw();
        createButton.draw();
        if (list.size() == 0)
            Label::drawWrapped("You are not in any study group yet. Give a new one a name and press Create; "
                               "then add classmates by their username.",
                               (int)area.x + 24, (int)area.y + TOP + 20, (int)area.width - 48, Theme::FONT_NORMAL,
                               Theme::get().getMutedText());
        list.draw();
    }
};

#endif
