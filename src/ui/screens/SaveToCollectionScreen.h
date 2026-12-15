#ifndef SAVETOCOLLECTIONSCREEN_H
#define SAVETOCOLLECTIONSCREEN_H

#include <string>
#include "core/IdList.h"
#include "core/ValidationException.h"
#include "models/Collection.h"
#include "services/GroupManager.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/TextBox.h"

// P8: put one post into your named collections (or take it out), or make a new
// collection and save the post there. Every rule (whose collection, may this post be
// saved, unique names, at most 10) is checked by GroupManager; this screen only asks.
class SaveToCollectionScreen : public Screen {
private:
    int postId;
    Button rows[GroupManager::MAX_COLLECTIONS];
    IdList shownIds;          // the collection behind each row
    TextBox nameBox;
    Button createButton;
    std::string error;
    float nameY;

    int me() const { return context.session().currentUserId(); }

    void toggle(int collectionId) {
        const Collection* collection = context.groups().findCollection(collectionId);
        if (collection == nullptr) return;
        bool in = collection->contains(postId);
        try {
            context.groups().setInCollection(collectionId, me(), postId, !in, context.posts());
            context.screens().showToast((in ? "Taken out of " : "Saved to ") + collection->getName());
            error = "";
        } catch (const ValidationException& e) {
            error = e.what();
        }
    }

    void create() {
        try {
            int id = context.groups().createCollection(me(), nameBox.getText());
            context.groups().setInCollection(id, me(), postId, true, context.posts());
            context.screens().showToast("Saved to " + context.groups().findCollection(id)->getName());
            nameBox.clear();
            error = "";
        } catch (const ValidationException& e) {
            error = e.what();
        }
    }

public:
    SaveToCollectionScreen(AppContext& appContext, int id)
        : Screen(appContext), postId(id), nameBox("New collection, e.g. Exam notes", Collection::MAX_NAME),
          createButton("Create and save here"), nameY(0.0f) {}

    std::string title() const override { return "Save to collection"; }

    void update(Rectangle area) override {
        if (context.posts().findById(postId) == nullptr) {   // deleted meanwhile
            context.screens().pop();
            return;
        }
        float x = area.x + 24.0f;
        float width = area.width - 48.0f;
        float y = area.y + 52.0f;
        shownIds = context.groups().collectionsOf(me());
        for (int i = 0; i < shownIds.size() && i < GroupManager::MAX_COLLECTIONS; i++) {
            const Collection* collection = context.groups().findCollection(shownIds[i]);
            bool in = collection->contains(postId);
            rows[i].setLabel(collection->getName() + (in ? "  -  saved here" : ""));
            rows[i].setStyle(in ? BUTTON_PRIMARY : BUTTON_SECONDARY);
            rows[i].setTooltip(in ? "Take it out of this collection" : "Save it in this collection");
            rows[i].setBounds(Rectangle{ x, y, width, 40.0f });
            rows[i].update();
            y += 48.0f;
        }
        nameY = y + 8.0f;
        nameBox.setBounds(Rectangle{ x, nameY, width, 44.0f });
        y = nameY + 52.0f;
        if (!error.empty()) y += (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 8.0f;
        createButton.setBounds(Rectangle{ x, y, width, 44.0f });
        nameBox.update();
        createButton.update();

        for (int i = 0; i < shownIds.size() && i < GroupManager::MAX_COLLECTIONS; i++)
            if (rows[i].wasClicked()) toggle(shownIds[i]);
        if (createButton.wasClicked() || nameBox.wasSubmitted()) create();
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        std::string hint = shownIds.size() == 0 ? "No collections yet. Name one below." : "Your collections (only you see them):";
        DrawText(hint.c_str(), (int)area.x + 24, (int)area.y + 20, Theme::FONT_SMALL, theme.getMutedText());
        for (int i = 0; i < shownIds.size() && i < GroupManager::MAX_COLLECTIONS; i++) rows[i].draw();
        nameBox.draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 24, (int)nameY + 52, (int)area.width - 48, Theme::FONT_SMALL, theme.getDanger());
        createButton.draw();
    }
};

#endif
