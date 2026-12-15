#ifndef REPORTSCREEN_H
#define REPORTSCREEN_H

#include <string>
#include "core/ValidationException.h"
#include "models/Report.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"

// I5: report a post. Choose a reason, then Send; ReportManager checks the rules (not
// your own post, only one you may see, once) and puts it in the Admin queue.
class ReportScreen : public Screen {
private:
    int postId;
    Button reasonButtons[REPORT_REASON_COUNT];
    int chosen;          // -1 = no reason yet
    Button sendButton;
    std::string error;
    float errorY;

    void send() {
        if (chosen < 0) {
            error = "Choose a reason first";
            return;
        }
        try {
            context.reports().report(postId, context.session().currentUserId(), (ReportReason)chosen);
            context.screens().showToast("Reported. An admin will look at it.");
            context.screens().pop();
        } catch (const ValidationException& e) {
            error = e.what();
        }
    }

public:
    ReportScreen(AppContext& appContext, int id) : Screen(appContext), postId(id), chosen(-1), sendButton("Send report"), errorY(0.0f) {
        for (int i = 0; i < REPORT_REASON_COUNT; i++)
            reasonButtons[i].setLabel(Report::reasonLabel((ReportReason)i)).setStyle(BUTTON_SECONDARY);
    }

    std::string title() const override { return "Report post"; }

    void update(Rectangle area) override {
        if (context.posts().findById(postId) == nullptr) {   // deleted meanwhile
            context.screens().pop();
            return;
        }
        float x = area.x + 24.0f;
        float width = area.width - 48.0f;
        float y = area.y + 52.0f;
        for (int i = 0; i < REPORT_REASON_COUNT; i++) {
            reasonButtons[i].setStyle(i == chosen ? BUTTON_PRIMARY : BUTTON_SECONDARY);
            reasonButtons[i].setBounds(Rectangle{ x, y, width, 42.0f });
            reasonButtons[i].update();
            if (reasonButtons[i].wasClicked()) {
                chosen = i;
                error = "";
            }
            y += 50.0f;
        }
        errorY = y + 4.0f;
        if (!error.empty()) y += (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 12.0f;
        sendButton.setBounds(Rectangle{ x, y + 8.0f, width, 46.0f });
        sendButton.update();
        if (sendButton.wasClicked()) send();
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        DrawText("Why are you reporting this post?", (int)area.x + 24, (int)area.y + 20, Theme::FONT_NORMAL, theme.getText());
        for (int i = 0; i < REPORT_REASON_COUNT; i++) reasonButtons[i].draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 24, (int)errorY, (int)area.width - 48, Theme::FONT_SMALL, theme.getDanger());
        sendButton.draw();
    }
};

#endif
