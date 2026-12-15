#ifndef NEWSTORYSCREEN_H
#define NEWSTORYSCREEN_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/DrawContext.h"
#include "services/ImageEditor.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"

// Adds a story (S1): choose one of the app pictures (or drop a picture on the window),
// see it, then "Share to story". The picture is cut square and made 720 x 720 by the same
// ImageEditor as posts and chat photos, saved through ImageStore, and handed to
// StoryManager::post. If the story is refused, the saved file is deleted again.
class NewStoryScreen : public Screen {
private:
    static const int MAX_LIBRARY = 12;
    static constexpr const char* PREVIEW = "*story";   // the preview's name in ImageStore

    ImageEditor editor;
    std::string library[MAX_LIBRARY];   // paths of the app pictures
    Button libraryButtons[MAX_LIBRARY];
    int libraryCount;
    Button shareButton;
    std::string error;
    Rectangle previewRect;
    float errorY;

    int me() const { return context.session().currentUserId(); }

    void openPicture(const std::string& path) {
        try {
            editor.open(context.images().openPicture(path));   // the editor keeps its own copy
            context.images().setPicture(PREVIEW, editor.preview());
            error = "";
        } catch (const AppException& e) {
            error = e.what();
        }
    }

    void share() {
        if (!editor.hasPicture()) {
            error = "Choose a picture first";
            return;
        }
        std::string saved = "";
        try {
            saved = context.images().savePostPicture(editor.result());
            context.stories().post(me(), saved);
            context.screens().showToast("Added to your story");
            context.screens().pop();
        } catch (const AppException& e) {
            if (!saved.empty()) {
                try {
                    context.images().deletePostPicture(saved);
                } catch (const AppException&) {
                    // a leftover file does no harm
                }
            }
            error = e.what();
        }
    }

public:
    explicit NewStoryScreen(AppContext& appContext)
        : Screen(appContext), libraryCount(0), shareButton("Share to story"), previewRect{ 0, 0, 0, 0 }, errorY(0.0f) {
        shareButton.setTooltip("Everyone who follows you sees it for 24 hours");
        libraryCount = context.images().listLibrary(library, MAX_LIBRARY);
        for (int i = 0; i < libraryCount; i++) {
            std::string name = GetFileName(library[i].c_str());
            libraryButtons[i].setLabel(name.length() > 12 ? name.substr(0, 11) + "." : name).setTooltip(name);
            libraryButtons[i].setStyle(BUTTON_SECONDARY);
        }
    }

    ~NewStoryScreen() { context.images().forget(PREVIEW); }

    std::string title() const override { return "New story"; }

    void update(Rectangle area) override {
        if (IsFileDropped()) {
            FilePathList dropped = LoadDroppedFiles();
            if (dropped.count > 0) openPicture(dropped.paths[0]);
            UnloadDroppedFiles(dropped);
        }
        float x = area.x + 16.0f;
        float width = area.width - 32.0f;
        float y = area.y + 44.0f;
        float rowX = x;
        for (int i = 0; i < libraryCount; i++) {   // the picture names, in rows that wrap
            float buttonWidth = (float)MeasureText(libraryButtons[i].getLabel().c_str(), Theme::FONT_NORMAL) + 20.0f;
            if (rowX + buttonWidth > x + width) {
                rowX = x;
                y += 42.0f;
            }
            libraryButtons[i].setBounds(Rectangle{ rowX, y, buttonWidth, 36.0f });
            libraryButtons[i].update();
            if (libraryButtons[i].wasClicked()) openPicture(library[i]);
            rowX += buttonWidth + 6.0f;
        }
        y += 52.0f;
        float side = width;
        float room = area.y + area.height - y - 100.0f;
        if (room < side) side = room;
        if (side < 60.0f) side = 60.0f;
        previewRect = Rectangle{ area.x + (area.width - side) / 2.0f, y, side, side };
        errorY = previewRect.y + side + 8.0f;
        shareButton.setBounds(Rectangle{ x, errorY + (error.empty() ? 4.0f : 30.0f), width, 44.0f });
        shareButton.setEnabled(editor.hasPicture());
        shareButton.update();
        if (shareButton.wasClicked()) share();
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        DrawText("Choose a picture, or drop one on the window", (int)area.x + 16, (int)area.y + 16, Theme::FONT_SMALL,
                 theme.getMutedText());
        for (int i = 0; i < libraryCount; i++) libraryButtons[i].draw();
        if (editor.hasPicture()) {
            DrawContext(previewRect, me(), Time::now(), context.users(), &context.images()).drawPicture(PREVIEW, previewRect);
        } else {
            DrawRectangleRec(previewRect, theme.getSurface());
            DrawRectangleLinesEx(previewRect, 1.0f, theme.getBorder());
            Label::drawWrapped("Your story shows here", (int)previewRect.x + 16, (int)(previewRect.y + previewRect.height / 2.0f) - 8,
                               (int)previewRect.width - 32, Theme::FONT_SMALL, theme.getMutedText());
        }
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 16, (int)errorY, (int)area.width - 32, Theme::FONT_SMALL, theme.getDanger());
        shareButton.draw();
    }
};

#endif
