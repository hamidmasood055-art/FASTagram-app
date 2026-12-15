#ifndef SWITCHACCOUNTSCREEN_H
#define SWITCHACCOUNTSCREEN_H

#include <string>
#include "core/Session.h"
#include "ui/screens/LoginScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "core/Icons.h"

// Settings > Switch account (A7): the accounts open in this session.
// Clicking one switches to it without a password - one call on Session.
// "Add account" logs in one more account.
class SwitchAccountScreen : public Screen {
private:
    Button rows[Session::MAX_OPEN];
    Avatar avatars[Session::MAX_OPEN];
    int shown;
    Button addButton;

    static const int ROW_HEIGHT = 64;

    const Account* accountAt(int index) const {
        return context.users().findById(context.session().openAccounts()[index]);
    }

public:
    explicit SwitchAccountScreen(AppContext& appContext)
        : Screen(appContext),
          rows{ Button("", BUTTON_SECONDARY), Button("", BUTTON_SECONDARY), Button("", BUTTON_SECONDARY),
                Button("", BUTTON_SECONDARY), Button("", BUTTON_SECONDARY) },
          shown(0), addButton("Add account", BUTTON_SECONDARY) {}

    std::string title() const override { return "Switch account"; }

    void update(Rectangle area) override {
        float x = area.x + 20.0f;
        float width = area.width - 40.0f;
        float y = area.y + 20.0f;
        shown = context.session().openAccounts().size();
        for (int i = 0; i < shown; i++) {
            rows[i].setBounds(Rectangle{ x, y, width, (float)ROW_HEIGHT - 8.0f });
            avatars[i].setBounds(Rectangle{ x + 10.0f, y + 8.0f, 40.0f, 40.0f });
            const Account* account = accountAt(i);
            avatars[i].setName(account != nullptr ? account->getUsername() : "?");
            avatars[i].setPicture(account != nullptr && !account->getAvatar().empty() ? context.images().find(account->getAvatar()) : nullptr);
            y += ROW_HEIGHT;
        }
        addButton.setEnabled(shown < Session::MAX_OPEN);
        addButton.setBounds(Rectangle{ x, y + 8.0f, width, 46.0f });

        for (int i = 0; i < shown; i++) {
            rows[i].update();
            int id = context.session().openAccounts()[i];
            if (rows[i].wasClicked() && id != context.session().currentUserId()) {
                context.session().switchTo(id);
                context.requestMainWindow();
                const Account* account = accountAt(i);
                if (account != nullptr) context.screens().showToast("Switched to @" + account->getUsername());
                return;
            }
        }
        addButton.update();
        if (addButton.wasClicked()) context.screens().push(new LoginScreen(context, true));
    }

    void draw(Rectangle area) const override {
        (void)area;
        const Theme& theme = Theme::get();
        for (int i = 0; i < shown; i++) {
            rows[i].draw();
            avatars[i].draw();
            const Account* account = accountAt(i);
            if (account == nullptr) continue;
            Rectangle r = rows[i].getBounds();
            DrawText(account->getDisplayName().c_str(), (int)r.x + 62, (int)r.y + 10, Theme::FONT_NORMAL, theme.getText());
            DrawText(("@" + account->getUsername() + "  -  " + account->badgeLabel()).c_str(), (int)r.x + 62, (int)r.y + 32,
                     Theme::FONT_SMALL, theme.getMutedText());
            if (account->getId() == context.session().currentUserId())
                Icons::draw(ICON_CHECK, Vector2{ r.x + r.width - 28.0f, r.y + r.height / 2.0f }, 22.0f, theme.getAccent());
        }
        addButton.draw();
    }
};

#endif
