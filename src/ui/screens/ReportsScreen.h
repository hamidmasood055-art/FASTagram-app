#ifndef REPORTSSCREEN_H
#define REPORTSSCREEN_H

#include <string>
#include "models/Report.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/ScrollView.h"

// I5: the Admin queue (Settings > Reports, only for accounts that canReadReports()).
// It only READS ReportManager's list, newest first: the reason, the post and its author,
// who reported it and when, with Open to look at the post (where an Admin may delete it;
// a deleted post's reports leave the queue by themselves).
class ReportsScreen : public Screen {
private:
    static const int MAX_SHOWN = 50;   // the newest 50 reports
    static const int ROW = 74;

    ScrollView scroll;
    Button openButtons[MAX_SHOWN];
    int shown;

    // The index in ReportManager of the i-th row (newest first).
    int reportIndex(int row) const { return context.reports().size() - 1 - row; }

    std::string firstLine(const Report& report) const {
        const Post* post = context.posts().findById(report.getPostId());
        std::string author = post != nullptr ? "@" + context.users().nameOf(post->getAuthorId()) : std::string("?");
        return Report::reasonLabel(report.getReason()) + "  -  post " + std::to_string(report.getPostId()) + " by " + author;
    }

    std::string secondLine(const Report& report) const {
        return "reported by @" + context.users().nameOf(report.getReporterId()) + "  -  " + report.getTime().dateText();
    }

public:
    explicit ReportsScreen(AppContext& appContext) : Screen(appContext), shown(0) {
        for (int i = 0; i < MAX_SHOWN; i++) openButtons[i].setLabel("Open").setStyle(BUTTON_SECONDARY);
    }

    std::string title() const override { return "Reports"; }

    void update(Rectangle area) override {
        const Account* me = context.users().findById(context.session().currentUserId());
        if (me == nullptr || !me->canReadReports()) {   // only an Admin reads the queue
            context.screens().pop();
            return;
        }
        shown = context.reports().size() < MAX_SHOWN ? context.reports().size() : MAX_SHOWN;
        scroll.setBounds(area);
        scroll.setContentHeight((float)(shown * ROW + 16));
        scroll.update();
        int open = -1;
        for (int i = 0; i < shown; i++) {
            float y = area.y + 8.0f + i * ROW - scroll.getOffset();
            openButtons[i].setBounds(Rectangle{ area.x + area.width - 96.0f, y + 16.0f, 80.0f, 34.0f });
            openButtons[i].setClip(area);
            openButtons[i].update();
            if (openButtons[i].wasClicked()) open = i;
        }
        if (open >= 0) {
            int postId = context.reports().at(reportIndex(open)).getPostId();
            if (context.posts().findById(postId) != nullptr) context.screens().push(new PostDetailScreen(context, postId));
        }
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        if (shown == 0) {
            Label::drawWrapped("No reports. When someone reports a post it appears here.", (int)area.x + 24, (int)area.y + 24,
                               (int)area.width - 48, Theme::FONT_NORMAL, theme.getMutedText());
            return;
        }
        scroll.begin();
        for (int i = 0; i < shown; i++) {
            const Report& report = context.reports().at(reportIndex(i));
            float y = area.y + 8.0f + i * ROW - scroll.getOffset();
            DrawText(firstLine(report).c_str(), (int)area.x + 16, (int)y + 14, Theme::FONT_SMALL, theme.getText());
            DrawText(secondLine(report).c_str(), (int)area.x + 16, (int)y + 38, Theme::FONT_SMALL - 2, theme.getMutedText());
            openButtons[i].draw();
            DrawLineEx(Vector2{ area.x + 16.0f, y + ROW - 2.0f }, Vector2{ area.x + area.width - 16.0f, y + ROW - 2.0f }, 1.0f,
                       theme.getBorder());
        }
        scroll.end();
        scroll.draw();
    }
};

#endif
