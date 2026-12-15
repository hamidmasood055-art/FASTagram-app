#ifndef CHANGEPASSWORDSCREEN_H
#define CHANGEPASSWORDSCREEN_H

#include <string>
#include "core/ValidationException.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/TextBox.h"

// Settings > Change password. UserManager checks the current password and
// the Account class checks the new one.
class ChangePasswordScreen : public Screen {
private:
    TextBox current;
    TextBox fresh;
    TextBox confirm;
    Button saveButton;
    std::string error;
    float errorY;

    void save() {
        if (fresh.getText() != confirm.getText()) {
            error = "The two new passwords do not match";
            return;
        }
        try {
            context.users().changePassword(context.session().currentUserId(), current.getText(), fresh.getText());
            context.screens().showToast("Password changed");
            context.screens().pop();
        } catch (const ValidationException& e) {
            error = e.what();
        }
    }

public:
    explicit ChangePasswordScreen(AppContext& appContext)
        : Screen(appContext), current("Current password", Account::MAX_PASSWORD, true),
          fresh("New password (6+ characters)", Account::MAX_PASSWORD, true),
          confirm("Confirm new password", Account::MAX_PASSWORD, true), saveButton("Save"), errorY(0.0f) {}

    std::string title() const override { return "Change password"; }

    void onShow() override { current.setFocused(true); }

    void update(Rectangle area) override {
        float x = area.x + 24.0f;
        float width = area.width - 48.0f;
        float y = area.y + 24.0f;
        TextBox* fields[3] = { &current, &fresh, &confirm };
        for (int i = 0; i < 3; i++) {
            fields[i]->setBounds(Rectangle{ x, y, width, 44.0f });
            y += 56.0f;
        }
        errorY = y;
        y += error.empty() ? 8.0f : (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 12.0f;
        saveButton.setBounds(Rectangle{ x, y, width, 46.0f });

        for (int i = 0; i < 3; i++) fields[i]->update();
        TextBox::handleTab(fields, 3);
        saveButton.update();
        if (saveButton.wasClicked() || confirm.wasSubmitted()) save();
    }

    void draw(Rectangle area) const override {
        current.draw();
        fresh.draw();
        confirm.draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 24, (int)errorY, (int)area.width - 48, Theme::FONT_SMALL, Theme::get().getDanger());
        saveButton.draw();
    }
};

#endif
