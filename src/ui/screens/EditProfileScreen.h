#ifndef EDITPROFILESCREEN_H
#define EDITPROFILESCREEN_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/Picture.h"
#include "core/ValidationException.h"
#include "services/ImageEditor.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Toggle.h"

// Edit profile (A4, A5): display name, bio, avatar picture and the private switch.
// The screen only collects input; the account's own setters (through UserManager)
// check every rule, so the change shows everywhere the account appears.
// A picture is chosen from the app pictures or dropped onto the window; its middle
// square is kept. Nothing is saved until Save.
class EditProfileScreen : public Screen {
private:
    static const int MAX_LIBRARY = 6;
    static constexpr const char* PREVIEW = "*avatar";   // the store name of the picture being chosen

    ScrollView scroll;
    Avatar avatar;
    TextBox nameBox;
    TextBox bioBox;
    Toggle privateToggle;
    std::string library[MAX_LIBRARY];   // paths of the app pictures
    int libraryCount;
    Button libraryButtons[MAX_LIBRARY];
    Button removePictureButton;
    Button saveButton;
    Picture chosen;          // the new avatar (square), empty if none was chosen
    bool removePicture;      // "Remove picture" was pressed
    std::string error;
    float pictureY;          // where the labels go, worked out in update()
    float nameY;
    float bioY;
    float errorY;

    const Account* me() const { return context.users().findById(context.session().currentUserId()); }

    void choosePicture(const std::string& path) {
        try {
            chosen = ImageEditor::scaled(ImageEditor::cropSquare(context.images().openPicture(path), 0.5f), 256);
            Picture round = chosen;
            round.cutToCircle();
            context.images().setPicture(PREVIEW, round);
            removePicture = false;
            error = "";
        } catch (const AppException& e) {
            error = e.what();
        }
    }

    // The picture the avatar shows now: the new one, none, or the saved one.
    const Texture2D* currentPicture(const Account& account) const {
        if (!chosen.isEmpty()) return context.images().find(PREVIEW);
        if (removePicture || account.getAvatar().empty()) return nullptr;
        return context.images().find(account.getAvatar());
    }

    void deletePictureFile(const std::string& fileName) {
        if (fileName.empty()) return;
        try {
            context.images().deletePostPicture(fileName);
        } catch (const AppException& e) {
            TraceLog(LOG_WARNING, "FASTagram: %s", e.what());   // a leftover file does no harm
        }
    }

    void save(const Account& account) {
        int id = account.getId();
        try {
            context.users().updateProfile(id, nameBox.getText(), bioBox.getText());   // checked first: nothing saved if refused
            if (privateToggle.isOn() != account.isPrivate()) context.users().setPrivate(id, privateToggle.isOn());
            if (!chosen.isEmpty()) deletePictureFile(context.users().setAvatar(id, context.images().saveAvatarPicture(chosen)));
            else if (removePicture) deletePictureFile(context.users().setAvatar(id, ""));
        } catch (const AppException& e) {
            error = e.what();
            return;
        }
        context.screens().showToast("Profile saved");
        context.screens().pop();
    }

public:
    explicit EditProfileScreen(AppContext& appContext)
        : Screen(appContext), nameBox("Display name", Account::MAX_DISPLAY_NAME), bioBox("Bio", Account::MAX_BIO),
          privateToggle("Private account"), libraryCount(0), removePictureButton("Remove picture", BUTTON_SECONDARY),
          saveButton("Save"), removePicture(false), pictureY(0.0f), nameY(0.0f), bioY(0.0f), errorY(0.0f) {
        privateToggle.setTooltip("Only approved followers see your posts");
        const Account* account = me();
        if (account != nullptr) {
            nameBox.setText(account->getDisplayName());
            bioBox.setText(account->getBio());
            privateToggle.setOn(account->isPrivate());
        }
        libraryCount = context.images().listLibrary(library, MAX_LIBRARY);
        for (int i = 0; i < libraryCount; i++) {
            std::string name = GetFileName(library[i].c_str());
            libraryButtons[i].setLabel(name.length() > 12 ? name.substr(0, 11) + "." : name).setTooltip(name);
            libraryButtons[i].setStyle(BUTTON_SECONDARY);
        }
    }

    EditProfileScreen(const EditProfileScreen&) = delete;
    EditProfileScreen& operator=(const EditProfileScreen&) = delete;

    // The preview texture is not needed once the screen is gone (screens close while the window still exists).
    ~EditProfileScreen() { context.images().forget(PREVIEW); }

    std::string title() const override { return "Edit profile"; }

    void update(Rectangle area) override {
        const Account* account = me();
        if (account == nullptr) {
            context.screens().pop();
            return;
        }
        if (IsFileDropped()) {
            FilePathList dropped = LoadDroppedFiles();
            if (dropped.count > 0) choosePicture(dropped.paths[0]);
            UnloadDroppedFiles(dropped);
        }

        scroll.setBounds(area);
        scroll.update();
        float x = area.x + 20.0f;
        float width = area.width - 40.0f;
        float y = area.y + 16.0f - scroll.getOffset();

        avatar.setBounds(Rectangle{ x + width / 2.0f - 48.0f, y, 96.0f, 96.0f });
        avatar.setName(account->getUsername()).setPicture(currentPicture(*account));
        y += 108.0f;
        pictureY = y;
        y += 24.0f;
        float cell = (width - 16.0f) / 3.0f;
        for (int i = 0; i < libraryCount; i++) {
            libraryButtons[i].setBounds(Rectangle{ x + (i % 3) * (cell + 8.0f), y + (i / 3) * 40.0f, cell, 32.0f });
        }
        y += ((libraryCount + 2) / 3) * 40.0f;
        removePictureButton.setBounds(Rectangle{ x, y, width, 36.0f });
        y += 52.0f;
        nameY = y;
        y += 22.0f;
        nameBox.setBounds(Rectangle{ x, y, width, 44.0f });
        y += 56.0f;
        bioY = y;
        y += 22.0f;
        bioBox.setBounds(Rectangle{ x, y, width, 44.0f });
        y += 56.0f;
        privateToggle.setBounds(Rectangle{ x, y, width, 44.0f });
        y += 56.0f;
        errorY = y;
        if (!error.empty()) y += (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 10.0f;
        saveButton.setBounds(Rectangle{ x, y, width, 44.0f });
        y += 60.0f;
        scroll.setContentHeight(y - (area.y - scroll.getOffset()));

        Widget* widgets[5] = { &removePictureButton, &nameBox, &bioBox, &privateToggle, &saveButton };
        for (int i = 0; i < 5; i++) widgets[i]->setClip(area);
        for (int i = 0; i < libraryCount; i++) {
            libraryButtons[i].setClip(area);
            libraryButtons[i].update();
            if (libraryButtons[i].wasClicked()) choosePicture(library[i]);
        }
        removePictureButton.setEnabled(!chosen.isEmpty() || (!removePicture && !account->getAvatar().empty()));
        for (int i = 0; i < 5; i++) widgets[i]->update();
        TextBox* boxes[2] = { &nameBox, &bioBox };
        TextBox::handleTab(boxes, 2);

        if (removePictureButton.wasClicked()) {
            chosen = Picture();
            context.images().forget(PREVIEW);
            removePicture = true;
        }
        if (saveButton.wasClicked() || nameBox.wasSubmitted() || bioBox.wasSubmitted()) save(*account);
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        scroll.begin();
        avatar.draw();
        DrawText("PICTURE  -  choose one, or drop a file on the window", (int)area.x + 20, (int)pictureY, Theme::FONT_SMALL - 2,
                 theme.getMutedText());
        for (int i = 0; i < libraryCount; i++) libraryButtons[i].draw();
        removePictureButton.draw();
        DrawText("DISPLAY NAME", (int)area.x + 20, (int)nameY, Theme::FONT_SMALL - 2, theme.getMutedText());
        std::string bioCount = std::to_string(bioBox.getText().length()) + "/" + std::to_string(Account::MAX_BIO);
        DrawText(("BIO  " + bioCount).c_str(), (int)area.x + 20, (int)bioY, Theme::FONT_SMALL - 2, theme.getMutedText());
        nameBox.draw();
        bioBox.draw();
        privateToggle.draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 20, (int)errorY, (int)area.width - 40, Theme::FONT_SMALL, theme.getDanger());
        saveButton.draw();
        scroll.end();
        scroll.draw();
    }
};

#endif
