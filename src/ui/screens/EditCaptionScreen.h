#ifndef EDITCAPTIONSCREEN_H
#define EDITCAPTIONSCREEN_H

#include <string>
#include "core/ValidationException.h"
#include "models/Post.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/TextBox.h"

// P5: the author changes a post's caption. PostManager checks that the
// editor is the author; the post checks the caption rules.
class EditCaptionScreen : public Screen {
private:
    int postId;
    TextBox caption;
    Button saveButton;
    std::string error;
    float counterY;

    void save() {
        const Account* me = context.users().findById(context.session().currentUserId());
        if (me == nullptr) return;
        try {
            context.posts().editCaption(postId, *me, caption.getText());
            context.screens().showToast("Caption saved");
            context.screens().pop();
        } catch (const ValidationException& e) {
            error = e.what();
        }
    }

public:
    EditCaptionScreen(AppContext& appContext, int id)
        : Screen(appContext), postId(id), caption("Write a caption", Post::MAX_CAPTION), saveButton("Save"), counterY(0.0f) {
        caption.allowUnicode();   // Urdu (B3) and emoji (B4)
        const Post* post = context.posts().findById(postId);
        if (post != nullptr) caption.setText(post->getCaption());
    }

    std::string title() const override { return "Edit caption"; }

    void onShow() override { caption.setFocused(true); }

    void update(Rectangle area) override {
        float x = area.x + 24.0f;
        float width = area.width - 48.0f;
        caption.setBounds(Rectangle{ x, area.y + 24.0f, width, 44.0f });
        counterY = area.y + 76.0f;
        float y = counterY + 24.0f;
        if (!error.empty()) y += (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 8.0f;
        saveButton.setBounds(Rectangle{ x, y, width, 46.0f });
        caption.update();
        saveButton.update();
        if (saveButton.wasClicked() || caption.wasSubmitted()) save();
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        caption.draw();
        std::string counter = std::to_string(caption.length()) + "/" + std::to_string(Post::MAX_CAPTION);
        DrawText(counter.c_str(), (int)(area.x + area.width - 24 - MeasureText(counter.c_str(), Theme::FONT_SMALL)), (int)counterY,
                 Theme::FONT_SMALL, theme.getMutedText());
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 24, (int)counterY + 24, (int)area.width - 48, Theme::FONT_SMALL, theme.getDanger());
        saveButton.draw();
    }
};

#endif
