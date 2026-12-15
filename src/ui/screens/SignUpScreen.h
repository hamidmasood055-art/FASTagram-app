#ifndef SIGNUPSCREEN_H
#define SIGNUPSCREEN_H

#include <string>
#include "core/ValidationException.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/TextBox.h"

// The sign-up form (A1, A3, X1). The screen only collects the text and shows
// messages; every rule is checked by the Account classes and UserManager.
class SignUpScreen : public Screen {
private:
    bool insideMainWindow;   // opened from "Add account" while someone is signed in
    UserManager::SignUpKind kind;
    Button kindButtons[UserManager::SIGN_UP_KIND_COUNT];
    TextBox username;
    TextBox displayName;
    TextBox password;
    TextBox confirm;
    TextBox extra;           // roll number (Student) or department (Faculty)
    Button createButton;
    std::string error;
    float errorY;

    bool hasExtraField() const { return kind != UserManager::SIGN_UP_SOCIETY; }

    void chooseKind(UserManager::SignUpKind chosen) {
        kind = chosen;
        for (int i = 0; i < UserManager::SIGN_UP_KIND_COUNT; i++)
            kindButtons[i].setStyle(i == kind ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        extra.clear();
        extra.setPlaceholder(kind == UserManager::SIGN_UP_STUDENT ? "Roll number, e.g. i26-1234" : "Department");
        error = "";
    }

    void create() {
        if (password.getText() != confirm.getText()) {
            error = "The two passwords do not match";
            return;
        }
        try {
            Account& account = context.users().signUp(kind, username.getText(), displayName.getText(),
                                                      password.getText(), extra.getText());
            if (!context.session().logIn(account.getId())) {
                error = "Account created, but too many accounts are open. Log one out first.";
                return;
            }
            context.requestMainWindow();
            context.screens().showToast("Welcome, " + account.getDisplayName() + "!");
        } catch (const ValidationException& e) {
            error = e.what();
        }
    }

public:
    SignUpScreen(AppContext& appContext, bool fromMainWindow)
        : Screen(appContext), insideMainWindow(fromMainWindow), kind(UserManager::SIGN_UP_STUDENT),
          kindButtons{ Button("Student"), Button("Faculty", BUTTON_SECONDARY), Button("Society", BUTTON_SECONDARY) },
          username("Username (a-z, 0-9, . _)", Account::MAX_USERNAME),
          displayName("Display name", Account::MAX_DISPLAY_NAME),
          password("Password (6+ characters)", Account::MAX_PASSWORD, true),
          confirm("Confirm password", Account::MAX_PASSWORD, true),
          extra("Roll number, e.g. i26-1234", 40),
          createButton("Create account"), errorY(0.0f) {
        username.setTooltip("3-20 characters, starting with a letter");
    }

    std::string title() const override { return "Create account"; }
    bool showsBottomBar() const override { return insideMainWindow; }

    void onShow() override { username.setFocused(true); }

    void update(Rectangle area) override {
        float x = area.x + 24.0f;
        float width = area.width - 48.0f;
        float y = area.y + 20.0f;
        float third = (width - 16.0f) / 3.0f;
        for (int i = 0; i < UserManager::SIGN_UP_KIND_COUNT; i++)
            kindButtons[i].setBounds(Rectangle{ x + i * (third + 8.0f), y, third, 40.0f });
        y += 60.0f;

        TextBox* fields[5] = { &username, &displayName, &password, &confirm, &extra };
        int fieldCount = hasExtraField() ? 5 : 4;
        for (int i = 0; i < fieldCount; i++) {
            fields[i]->setBounds(Rectangle{ x, y, width, 44.0f });
            y += 56.0f;
        }
        errorY = y;
        y += error.empty() ? 8.0f : (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 12.0f;
        createButton.setBounds(Rectangle{ x, y, width, 46.0f });

        for (int i = 0; i < UserManager::SIGN_UP_KIND_COUNT; i++) {
            kindButtons[i].update();
            if (kindButtons[i].wasClicked()) chooseKind((UserManager::SignUpKind)i);
        }
        for (int i = 0; i < fieldCount; i++) fields[i]->update();
        TextBox::handleTab(fields, fieldCount);
        createButton.update();

        // Enter in the last box creates the account; Enter in another box moves to the next one.
        if (createButton.wasClicked() || fields[fieldCount - 1]->wasSubmitted()) {
            create();
            return;
        }
        for (int i = 0; i < fieldCount - 1; i++) {
            if (fields[i]->wasSubmitted()) {
                fields[i]->setFocused(false);
                fields[i + 1]->setFocused(true);
                break;
            }
        }
    }

    void draw(Rectangle area) const override {
        for (int i = 0; i < UserManager::SIGN_UP_KIND_COUNT; i++) kindButtons[i].draw();
        username.draw();
        displayName.draw();
        password.draw();
        confirm.draw();
        if (hasExtraField()) extra.draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 24, (int)errorY, (int)area.width - 48, Theme::FONT_SMALL, Theme::get().getDanger());
        createButton.draw();
    }
};

#endif
