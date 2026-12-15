#ifndef NEWPOSTSCREEN_H
#define NEWPOSTSCREEN_H

#include <string>
#include "raylib.h"
#include "core/AppException.h"
#include "core/DrawContext.h"
#include "core/Picture.h"
#include "core/Time.h"
#include "models/EventPost.h"
#include "models/Post.h"
#include "models/PostDraft.h"
#include "services/ImageEditor.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/Slider.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/Toggle.h"

// Tab 3, screen 04 (C1-C4): choose the kind of post, add a picture (drag a
// file onto the window or choose an app picture), crop and filter it, write
// the caption, choose when it appears (now, later at a chosen time (P10), or as a
// time capsule on a chosen date (X7)), a short video (B1), an event's title, date and venue (X3), Share, or Save draft to finish it later (C5:
// the draft waits on your profile's Drafts tab). The screen only collects input: PostFactory (through
// PostManager::publish) decides the post's class and the post checks every
// rule; pictures are opened and saved through ImageStore / FileManager.
class NewPostScreen : public Screen {
private:
    static const int KIND_COUNT = 8;
    static const int VIDEO_KIND = 7;   // the Video chip
    static const int MAX_LIBRARY = 12;
    static const int MAX_CAROUSEL = 5;
    static const int ROW = 52;
    static const int WHEN_COUNT = 3;   // Now, Later (P10), Time capsule (X7)

    PostKind kinds[KIND_COUNT];
    Button kindButtons[KIND_COUNT];
    int kindIndex;

    ImageEditor editor;          // works on its own copy of the chosen picture
    bool previewChanged;
    Slider cropSlider;
    Slider grayscaleSlider;
    Slider brightnessSlider;
    Slider contrastSlider;
    Slider blurSlider;
    int lastSliderValues[5];

    std::string library[MAX_LIBRARY];   // paths of the app pictures
    int libraryCount;
    Button libraryButtons[MAX_LIBRARY];

    std::string videoLibrary[MAX_LIBRARY];   // B1: paths of the app videos
    int videoLibraryCount;
    Button videoButtons[MAX_LIBRARY];
    std::string videoPath;              // the chosen video ("" = none); its cover shows in the preview

    Picture carousel[MAX_CAROUSEL];     // finished carousel pictures (deep copies)
    int carouselCount;
    Button addToCarouselButton;
    Button clearCarouselButton;

    TextBox caption;
    TextBox options[PostDraft::MAX_OPTIONS];
    Toggle foundToggle;
    TextBox item;
    TextBox place;
    TextBox eventTitle;   // X3
    TextBox eventDate;
    TextBox venue;
    Button whenButtons[WHEN_COUNT];
    int whenIndex;
    TextBox whenText;     // the time (Later) or the date (Time capsule), as typed
    float whenLabelY;
    Button draftButton;
    Button shareButton;
    std::string error;

    ScrollView scroll;
    Rectangle previewRect;   // where things go, worked out in update()
    float libraryY;
    float counterY;
    float errorY;
    float thumbsY;
    float thumbSize;

    PostKind kind() const { return kinds[kindIndex]; }
    bool usesPictures() const { return kind() == POST_PHOTO || kind() == POST_CAROUSEL; }
    static std::string carouselName(int index) { return "*carousel" + std::to_string(index); }

    Slider* sliders(int index) {
        Slider* all[5] = { &cropSlider, &grayscaleSlider, &brightnessSlider, &contrastSlider, &blurSlider };
        return all[index];
    }

    void resetSliders() {
        cropSlider.setValue(50);
        grayscaleSlider.setValue(0);
        brightnessSlider.setValue(0);
        contrastSlider.setValue(0);
        blurSlider.setValue(0);
        for (int i = 0; i < 5; i++) lastSliderValues[i] = sliders(i)->getValue();
    }

    void chooseKind(int index) {
        kindIndex = index;
        for (int i = 0; i < KIND_COUNT; i++) kindButtons[i].setStyle(i == kindIndex ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        const char* hints[KIND_COUNT] = { "Caption (optional)", "What's on your mind?", "Caption (optional)",
                                          "Question", "Notice text", "Description (optional)",
                                          "Description (optional)", "Caption (optional)" };
        caption.setPlaceholder(hints[kindIndex]);
        error = "";
    }

    void chooseWhen(int index) {
        whenIndex = index;
        for (int i = 0; i < WHEN_COUNT; i++) whenButtons[i].setStyle(i == whenIndex ? BUTTON_PRIMARY : BUTTON_SECONDARY);
        Time now = Time::now();
        if (whenIndex == 1) whenText.setPlaceholder("Date and time, e.g. " + now.plusSeconds(3600).dateText());
        if (whenIndex == 2) whenText.setPlaceholder("Open on date, e.g. " + now.plusSeconds(7 * 86400).dateText().substr(0, 10));
        error = "";
    }

    void openPictureFile(const std::string& path) {
        try {
            editor.open(context.images().openPicture(path));   // the editor keeps its own copy
            resetSliders();
            previewChanged = true;
            error = "";
            if (!usesPictures()) chooseKind(0);
        } catch (const AppException& e) {
            error = e.what();
        }
    }

    // B1: a video for the post. Its first frame is the cover; a file that is not a short .mpg is refused.
    void openVideoFile(const std::string& path) {
        try {
            context.images().setPicture("*video", context.videos().firstFrame(path));
            videoPath = path;
            chooseKind(VIDEO_KIND);
        } catch (const AppException& e) {
            error = e.what();
        }
    }

    void clearCarousel() {
        for (int i = 0; i < carouselCount; i++) context.images().forget(carouselName(i));
        carouselCount = 0;
    }

    void resetForm() {
        editor.clear();
        context.images().forget("*preview");
        clearCarousel();
        videoPath = "";
        context.images().forget("*video");
        caption.clear();
        for (int i = 0; i < PostDraft::MAX_OPTIONS; i++) options[i].clear();
        item.clear();
        place.clear();
        eventTitle.clear();
        eventDate.clear();
        venue.clear();
        foundToggle.setOn(false);
        whenText.clear();
        chooseWhen(0);
        resetSliders();
        error = "";
        scroll.scrollToTop();
    }

    // Share (asDraft false) or Save draft (true): the same form, the same rules.
    void share(bool asDraft) {
        const Account* me = context.users().findById(context.session().currentUserId());
        if (me == nullptr) return;
        std::string saved[MAX_CAROUSEL];
        int savedCount = 0;
        std::string savedVideo = "";
        try {
            PostDraft draft(kind());
            draft.setCaption(caption.getText());
            Time when;   // Time(0) = now
            if (whenIndex > 0) {
                when = Time::parse(whenText.getText());   // throws with a message for a badly typed time
                draft.setVisibleFrom(when, whenIndex == 2);
            }
            if (kind() == POST_PHOTO) {
                saved[savedCount++] = context.images().savePostPicture(editor.result());
                draft.addImage(saved[0]);
            } else if (kind() == POST_CAROUSEL) {
                if (carouselCount < 2) throw ValidationException("Add at least 2 pictures to the carousel");
                for (int i = 0; i < carouselCount; i++) {
                    saved[savedCount] = context.images().savePostPicture(carousel[i]);
                    draft.addImage(saved[savedCount]);
                    savedCount++;
                }
            }
            if (kind() == POST_VIDEO) {
                if (videoPath.empty()) throw ValidationException("Choose a video first");
                savedVideo = context.videos().saveVideo(videoPath);
                saved[savedCount++] = context.images().savePostPicture(context.videos().firstFrame(videoPath));
                draft.setVideo(savedVideo).addImage(saved[0]);
            }
            for (int i = 0; i < PostDraft::MAX_OPTIONS; i++)
                if (!options[i].getText().empty()) draft.addOption(options[i].getText());
            draft.setItem(item.getText()).setPlace(place.getText()).setFound(foundToggle.isOn());
            draft.setTitle(eventTitle.getText()).setVenue(venue.getText());
            if (kind() == POST_EVENT && !eventDate.getText().empty()) draft.setEventDate(Time::parse(eventDate.getText()));

            if (asDraft) {
                context.posts().saveDraft(draft, *me);
                resetForm();
                context.screens().showToast("Draft saved: Profile > Drafts");
                return;
            }
            context.posts().publish(draft, *me);
            int chosen = whenIndex;
            resetForm();
            if (chosen == 0) context.screens().showToast("Posted!");
            else if (chosen == 1) context.screens().showToast("Scheduled for " + when.dateText());
            else context.screens().showToast("Time capsule sealed until " + when.dateText().substr(0, 10));
            context.screens().openTab(ScreenManager::TAB_HOME);   // publishing returns to Home
        } catch (const AppException& e) {
            for (int i = 0; i < savedCount; i++) context.images().deletePostPicture(saved[i]);   // no orphan files
            if (!savedVideo.empty()) context.videos().deleteVideo(savedVideo);
            error = e.what();
        }
    }

    void placeWidget(Widget& widget, Rectangle area, float x, float y, float width, float height) {
        widget.setBounds(Rectangle{ x, y, width, height });
        widget.setClip(area);
        widget.update();
    }

public:
    explicit NewPostScreen(AppContext& appContext)
        : Screen(appContext),
          kinds{ POST_PHOTO, POST_TEXT, POST_CAROUSEL, POST_POLL, POST_NOTICE, POST_LOST_FOUND, POST_EVENT, POST_VIDEO },
          kindButtons{ Button("Photo"), Button("Text", BUTTON_SECONDARY), Button("Carousel", BUTTON_SECONDARY),
                       Button("Poll", BUTTON_SECONDARY), Button("Notice", BUTTON_SECONDARY), Button("Lost/Found", BUTTON_SECONDARY),
                       Button("Event", BUTTON_SECONDARY), Button("Video", BUTTON_SECONDARY) },
          kindIndex(0), previewChanged(false),
          cropSlider("Crop position", "%", 0, 100, 1, 50), grayscaleSlider("Grayscale", "%", 0, 100, 5, 0),
          brightnessSlider("Brightness", "%", -100, 100, 5, 0), contrastSlider("Contrast", "%", -100, 100, 5, 0),
          blurSlider("Blur", "%", 0, 100, 5, 0), libraryCount(0), videoLibraryCount(0), videoPath(""), carouselCount(0),
          addToCarouselButton("Add to carousel", BUTTON_SECONDARY), clearCarouselButton("Clear", BUTTON_SECONDARY),
          caption("Caption (optional)", Post::MAX_CAPTION),
          options{ TextBox("Option 1", 40), TextBox("Option 2", 40), TextBox("Option 3 (optional)", 40), TextBox("Option 4 (optional)", 40) },
          foundToggle("I found this item"), item("Item, e.g. Blue water bottle", 40), place("Place, e.g. Library", 60),
          eventTitle("Event title, e.g. Robotics workshop", EventPost::MAX_TITLE),
          eventDate("Date, e.g. " + Time::now().plusSeconds(7 * 86400).dateText().substr(0, 10) + " 18:00", 16),
          venue("Venue, e.g. Auditorium", EventPost::MAX_VENUE),
          whenButtons{ Button("Now"), Button("Later", BUTTON_SECONDARY), Button("Time capsule", BUTTON_SECONDARY) },
          whenIndex(0), whenText("", 16), whenLabelY(0.0f), draftButton("Save draft", BUTTON_SECONDARY), shareButton("Share"), previewRect{ 0, 0, 0, 0 }, libraryY(0.0f), counterY(0.0f), errorY(0.0f), thumbsY(0.0f), thumbSize(0.0f) {
        for (int i = 0; i < 5; i++) lastSliderValues[i] = sliders(i)->getValue();
        caption.allowUnicode().setTooltip("*bold* _italic_ #tag @name, emoji: Windows key + dot");
        kindButtons[VIDEO_KIND].setTooltip("A short video (.mpg, up to 60 seconds)");
        cropSlider.setTooltip("Move the square crop along the picture");
        kindButtons[6].setTooltip("A title, a date and a venue; people answer Going, Maybe or Can't go");
        draftButton.setTooltip("Keep it unfinished; publish it later from Profile > Drafts");
        whenButtons[0].setTooltip("Everyone sees it at once");
        whenButtons[1].setTooltip("It appears at the time you choose");
        whenButtons[2].setTooltip("It stays hidden until the date you choose, then opens");
    }

    std::string title() const override { return "New post"; }
    bool hasBack() const override { return false; }

    void onShow() override {
        libraryCount = context.images().listLibrary(library, MAX_LIBRARY);
        for (int i = 0; i < libraryCount; i++) {
            std::string name = GetFileName(library[i].c_str());
            libraryButtons[i].setLabel(name.length() > 12 ? name.substr(0, 11) + "." : name).setTooltip(name);
            libraryButtons[i].setStyle(BUTTON_SECONDARY);
        }
        videoLibraryCount = context.videos().listLibrary(videoLibrary, MAX_LIBRARY);
        for (int i = 0; i < videoLibraryCount; i++) {
            std::string name = GetFileName(videoLibrary[i].c_str());
            videoButtons[i].setLabel(name.length() > 12 ? name.substr(0, 11) + "." : name).setTooltip(name);
            videoButtons[i].setStyle(BUTTON_SECONDARY);
        }
        const Account* me = context.users().findById(context.session().currentUserId());
        bool mayPostNotice = me != nullptr && me->canPostNotice();
        kindButtons[4].setEnabled(mayPostNotice);
        kindButtons[4].setTooltip(mayPostNotice ? "An official notice, pinned above every feed"
                                                : "Only faculty, societies and admins can post notices");
        if (!mayPostNotice && kind() == POST_NOTICE) chooseKind(0);
    }

    void update(Rectangle area) override {
        // a picture (C2) or a video (B1) dragged onto the window
        if (IsFileDropped()) {
            FilePathList dropped = LoadDroppedFiles();
            if (dropped.count > 0 && FileManager::isVideoFile(dropped.paths[0])) openVideoFile(dropped.paths[0]);
            else if (dropped.count > 0) openPictureFile(dropped.paths[0]);
            UnloadDroppedFiles(dropped);
        }

        scroll.setBounds(area);
        scroll.update();
        float x = area.x + 20.0f;
        float width = area.width - 40.0f;
        float top = area.y + 12.0f - scroll.getOffset();
        float y = top;

        // kind chips: two rows of four (Lost/Found is a little wider than its neighbours)
        for (int i = 0; i < KIND_COUNT; i++) {
            float chip = (width - 24.0f) / 4.0f;
            float left = x + (i % 4) * (chip + 8.0f);
            if (i == 5) left -= 18.0f;
            float wide = i == 4 ? chip - 18.0f : (i == 5 ? chip + 18.0f : chip);
            placeWidget(kindButtons[i], area, left, y + (i / 4) * 44.0f, wide, 36.0f);
        }
        for (int i = 0; i < KIND_COUNT; i++)
            if (kindButtons[i].wasClicked()) chooseKind(i);
        y += 2 * 44.0f + 8.0f;

        if (usesPictures()) {
            float side = width < 300.0f ? width : 300.0f;
            previewRect = Rectangle{ area.x + (area.width - side) / 2.0f, y, side, side };
            y += side + 12.0f;
            libraryY = y;
            y += 24.0f;
            float cell = (width - 16.0f) / 3.0f;
            for (int i = 0; i < libraryCount; i++) {
                placeWidget(libraryButtons[i], area, x + (i % 3) * (cell + 8.0f), y + (i / 3) * 40.0f, cell, 32.0f);
                if (libraryButtons[i].wasClicked()) openPictureFile(library[i]);
            }
            y += ((libraryCount + 2) / 3) * 40.0f + 8.0f;

            if (editor.hasPicture()) {
                for (int i = 0; i < 5; i++) {
                    if (i == 0 && editor.isSquare()) continue;   // nothing to move on a square picture
                    placeWidget(*sliders(i), area, x, y, width, 50.0f);
                    y += 58.0f;
                }
                // sliders changed: give the editor the new strengths (chained setters)
                bool cropChanged = cropSlider.getValue() != lastSliderValues[0];
                bool filtersChanged = false;
                for (int i = 1; i < 5; i++) filtersChanged = filtersChanged || sliders(i)->getValue() != lastSliderValues[i];
                if (cropChanged) editor.setCropPosition(cropSlider.getValue() / 100.0f);
                if (filtersChanged)
                    editor.setGrayscale(grayscaleSlider.getValue() / 100.0f).setBrightness(brightnessSlider.getValue() / 100.0f)
                          .setContrast(contrastSlider.getValue() / 100.0f).setBlur(blurSlider.getValue() / 100.0f);
                if (cropChanged || filtersChanged) previewChanged = true;
                for (int i = 0; i < 5; i++) lastSliderValues[i] = sliders(i)->getValue();
            }

            if (kind() == POST_CAROUSEL) {
                float half = (width - 8.0f) / 2.0f;
                addToCarouselButton.setLabel("Add to carousel (" + std::to_string(carouselCount) + "/5)");
                addToCarouselButton.setEnabled(editor.hasPicture() && carouselCount < MAX_CAROUSEL);
                placeWidget(addToCarouselButton, area, x, y, half, 40.0f);
                placeWidget(clearCarouselButton, area, x + half + 8.0f, y, half, 40.0f);
                y += 50.0f;
                thumbsY = y;
                thumbSize = (width - 4 * 8.0f) / MAX_CAROUSEL;
                y += thumbSize + 12.0f;
                if (addToCarouselButton.wasClicked() && editor.hasPicture() && carouselCount < MAX_CAROUSEL) {
                    carousel[carouselCount] = editor.result();   // a finished deep copy
                    context.images().setPicture(carouselName(carouselCount), carousel[carouselCount]);
                    carouselCount++;
                    editor.clear();
                    context.images().forget("*preview");
                }
                if (clearCarouselButton.wasClicked()) clearCarousel();
            }
        }

        if (kind() == POST_VIDEO) {
            float side = width < 300.0f ? width : 300.0f;
            previewRect = Rectangle{ area.x + (area.width - side) / 2.0f, y, side, side };
            y += side + 12.0f;
            libraryY = y;
            y += 24.0f;
            float cell = (width - 16.0f) / 3.0f;
            for (int i = 0; i < videoLibraryCount; i++) {
                placeWidget(videoButtons[i], area, x + (i % 3) * (cell + 8.0f), y + (i / 3) * 40.0f, cell, 32.0f);
                if (videoButtons[i].wasClicked()) openVideoFile(videoLibrary[i]);
            }
            y += ((videoLibraryCount + 2) / 3) * 40.0f + 8.0f;
        }

        placeWidget(caption, area, x, y, width, 44.0f);
        counterY = y + 48.0f;
        y += 72.0f;

        if (kind() == POST_POLL) {
            for (int i = 0; i < PostDraft::MAX_OPTIONS; i++) {
                placeWidget(options[i], area, x, y, width, 44.0f);
                y += ROW;
            }
        }
        if (kind() == POST_EVENT) {
            placeWidget(eventTitle, area, x, y, width, 44.0f);
            y += ROW;
            placeWidget(eventDate, area, x, y, width, 44.0f);
            y += ROW;
            placeWidget(venue, area, x, y, width, 44.0f);
            y += ROW;
        }
        if (kind() == POST_LOST_FOUND) {
            placeWidget(foundToggle, area, x, y, width, 40.0f);
            y += 48.0f;
            placeWidget(item, area, x, y, width, 44.0f);
            y += ROW;
            placeWidget(place, area, x, y, width, 44.0f);
            y += ROW;
        }

        // when it appears (P10, X7)
        whenLabelY = y;
        y += 22.0f;
        float whenChip = (width - 16.0f) / 3.0f;
        for (int i = 0; i < WHEN_COUNT; i++) placeWidget(whenButtons[i], area, x + i * (whenChip + 8.0f), y, whenChip, 36.0f);
        for (int i = 0; i < WHEN_COUNT; i++)
            if (whenButtons[i].wasClicked()) chooseWhen(i);
        y += 44.0f;
        if (whenIndex > 0) {
            placeWidget(whenText, area, x, y, width, 44.0f);
            y += ROW;
        }

        errorY = y;
        if (!error.empty()) y += (float)Label::measureWrapped(error, (int)width, Theme::FONT_SMALL) + 10.0f;
        float half = (width - 8.0f) / 2.0f;
        placeWidget(draftButton, area, x, y, half, 46.0f);
        placeWidget(shareButton, area, x + half + 8.0f, y, half, 46.0f);
        y += 66.0f;
        scroll.setContentHeight(y - top);

        if (previewChanged && editor.hasPicture()) {
            context.images().setPicture("*preview", editor.preview());
            previewChanged = false;
        }
        if (shareButton.wasClicked()) share(false);
        if (draftButton.wasClicked()) share(true);
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        scroll.begin();
        for (int i = 0; i < KIND_COUNT; i++) kindButtons[i].draw();

        if (usesPictures()) {
            const Texture2D* preview = editor.hasPicture() ? context.images().find("*preview") : nullptr;
            if (preview != nullptr) {
                DrawTexturePro(*preview, Rectangle{ 0, 0, (float)preview->width, (float)preview->height }, previewRect,
                               Vector2{ 0, 0 }, 0.0f, WHITE);
            } else {
                DrawRectangleRec(previewRect, theme.getSurface());
                DrawRectangleLinesEx(previewRect, 2.0f, theme.getBorder());
                Label::drawWrapped("Drop a picture here\nor choose an app picture below", (int)previewRect.x + 20,
                                   (int)(previewRect.y + previewRect.height / 2.0f - 20.0f), (int)previewRect.width - 40,
                                   Theme::FONT_SMALL, theme.getMutedText());
            }
            DrawText("App pictures:", (int)area.x + 20, (int)libraryY, Theme::FONT_SMALL, theme.getMutedText());
            for (int i = 0; i < libraryCount; i++) libraryButtons[i].draw();
            if (editor.hasPicture()) {
                if (!editor.isSquare()) cropSlider.draw();
                grayscaleSlider.draw();
                brightnessSlider.draw();
                contrastSlider.draw();
                blurSlider.draw();
            }
            if (kind() == POST_CAROUSEL) {
                addToCarouselButton.draw();
                clearCarouselButton.draw();
                for (int i = 0; i < MAX_CAROUSEL; i++) {
                    Rectangle slot = { area.x + 20.0f + i * (thumbSize + 8.0f), thumbsY, thumbSize, thumbSize };
                    const Texture2D* thumb = i < carouselCount ? context.images().find(carouselName(i)) : nullptr;
                    if (thumb != nullptr)
                        DrawTexturePro(*thumb, Rectangle{ 0, 0, (float)thumb->width, (float)thumb->height }, slot, Vector2{ 0, 0 }, 0.0f, WHITE);
                    else
                        DrawRectangleLinesEx(slot, 1.0f, theme.getBorder());
                }
            }
        }

        if (kind() == POST_VIDEO) {
            const Texture2D* cover = videoPath.empty() ? nullptr : context.images().find("*video");
            if (cover != nullptr) {
                float side = (float)(cover->width < cover->height ? cover->width : cover->height);
                DrawTexturePro(*cover, Rectangle{ (cover->width - side) / 2.0f, (cover->height - side) / 2.0f, side, side },
                               previewRect, Vector2{ 0, 0 }, 0.0f, WHITE);
                DrawContext::drawPlaySign(previewRect);
            } else {
                DrawRectangleRec(previewRect, theme.getSurface());
                DrawRectangleLinesEx(previewRect, 2.0f, theme.getBorder());
                Label::drawWrapped("Drop a short .mpg video here\nor choose an app video below", (int)previewRect.x + 20,
                                   (int)(previewRect.y + previewRect.height / 2.0f - 20.0f), (int)previewRect.width - 40,
                                   Theme::FONT_SMALL, theme.getMutedText());
            }
            DrawText("App videos:", (int)area.x + 20, (int)libraryY, Theme::FONT_SMALL, theme.getMutedText());
            for (int i = 0; i < videoLibraryCount; i++) videoButtons[i].draw();
        }

        caption.draw();
        std::string counter = std::to_string(caption.length()) + "/" + std::to_string(Post::MAX_CAPTION);
        DrawText(counter.c_str(), (int)(area.x + area.width - 20 - MeasureText(counter.c_str(), Theme::FONT_SMALL)), (int)counterY,
                 Theme::FONT_SMALL, theme.getMutedText());
        if (kind() == POST_POLL)
            for (int i = 0; i < PostDraft::MAX_OPTIONS; i++) options[i].draw();
        if (kind() == POST_EVENT) {
            eventTitle.draw();
            eventDate.draw();
            venue.draw();
        }
        if (kind() == POST_LOST_FOUND) {
            foundToggle.draw();
            item.draw();
            place.draw();
        }
        DrawText("When:", (int)area.x + 20, (int)whenLabelY, Theme::FONT_SMALL, theme.getMutedText());
        for (int i = 0; i < WHEN_COUNT; i++) whenButtons[i].draw();
        if (whenIndex > 0) whenText.draw();
        if (!error.empty())
            Label::drawWrapped(error, (int)area.x + 20, (int)errorY, (int)area.width - 40, Theme::FONT_SMALL, theme.getDanger());
        draftButton.draw();
        shareButton.draw();
        scroll.end();
        scroll.draw();
    }
};

#endif
