#ifndef LOGINSCREEN_H
#define LOGINSCREEN_H

#include <string>
#include "core/ValidationException.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SignUpScreen.h"
#include "ui/widgets/AppMark.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/TextBox.h"

// Screen 01 (A2): log in, or open the sign-up form.
// Also used from Settings > Switch account > Add account (A7): then it is a
// normal detail screen with a back arrow, and logging in adds the account.
class LoginScreen : public Screen {
private:
    bool addingAccount;
    AppMark mark;
    TextBox username;
    TextBox password;
    Button logInButton;
    Button signUpButton;
    std::string error;
    float titleY;
    float errorY;
    float orY;

    void tryLogIn() {
        try {
            context.users().logIn(username.getText(), password.getText(), context.session());
            const Account* account = context.users().findById(context.session().currentUserId());
            context.requestMainWindow();
            if (account != nullptr) context.screens().showToast("Welcome, " + account->getDisplayName() + "!");
        } catch (const ValidationException& e) {
            error = e.what();
            password.clear();
            password.setFocused(true);
            username.setFocused(false);
        }
    }

public:
    LoginScreen(AppContext& appContext, bool addAnotherAccount)
        : Screen(appContext), addingAccount(addAnotherAccount),
          username("Username", Account::MAX_USERNAME), password("Password", Account::MAX_PASSWORD, true),
          logInButton("Log in"), signUpButton("Create an account", BUTTON_TEXT),
          titleY(0.0f), errorY(0.0f), orY(0.0f) {}

    std::string title() const override { return addingAccount ? "Add account" : "Log in"; }
    bool hasBack() const override { return addingAccount; }
    bool showsTopBar() const override { return addingAccount; }
    bool showsBottomBar() const override { return addingAccount; }

    void onShow() override {
        error = "";
        if (username.getText().empty()) username.setFocused(true);
    }

    void update(Rectangle area) override {
        float x = area.x + 32.0f;
        float width = area.width - 64.0f;
        float y = area.y + (addingAccount ? 24.0f : area.height * 0.12f);

        mark.setBounds(Rectangle{ area.x + area.width / 2.0f - 36.0f, y, 72.0f, 72.0f });
        y += 84.0f;
        titleY = y;
        y += 64.0f;
        username.setBounds(Rectangle{ x, y, width, 44.0f });
        y += 56.0f;
        password.setBounds(Rectangle{ x, y, width, 44.0f });
        y += 52.0f;
        errorY = y;
        y += error.empty() ? 8.0f : (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 12.0f;
        logInButton.setBounds(Rectangle{ x, y, width, 46.0f });
        y += 58.0f;
        orY = y;
        y += 24.0f;
        signUpButton.setBounds(Rectangle{ x, y, width, 36.0f });

        username.update();
        password.update();
        TextBox* fields[2] = { &username, &password };
        TextBox::handleTab(fields, 2);
        logInButton.update();
        signUpButton.update();

        if (username.wasSubmitted()) {
            username.setFocused(false);
            password.setFocused(true);
        }
        if (logInButton.wasClicked() || password.wasSubmitted()) tryLogIn();
        else if (signUpButton.wasClicked()) context.screens().push(new SignUpScreen(context, addingAccount));
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        mark.draw();
        const char* name = "FASTagram";
        DrawText(name, (int)(area.x + (area.width - MeasureText(name, Theme::FONT_TITLE)) / 2.0f), (int)titleY,
                 Theme::FONT_TITLE, theme.getText());
        const char* tagline = "Campus life, shared.";
        DrawText(tagline, (int)(area.x + (area.width - MeasureText(tagline, Theme::FONT_SMALL)) / 2.0f), (int)titleY + 36,
                 Theme::FONT_SMALL, theme.getMutedText());

        username.draw();
        password.draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 32, (int)errorY, (int)area.width - 64, Theme::FONT_SMALL, theme.getDanger());
        logInButton.draw();
        DrawText("or", (int)(area.x + (area.width - MeasureText("or", Theme::FONT_SMALL)) / 2.0f), (int)orY,
                 Theme::FONT_SMALL, theme.getMutedText());
        signUpButton.draw();
    }
};

#endif
