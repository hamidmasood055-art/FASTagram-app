#ifndef EXPLORESCREEN_H
#define EXPLORESCREEN_H

#include <string>
#include "core/IdList.h"
#include "core/SearchText.h"
#include "services/Feed.h"
#include "services/NewestFirst.h"
#include "services/SearchEngine.h"
#include "services/SearchHistory.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/PostMenu.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/IconButton.h"
#include "ui/widgets/ImageGrid.h"
#include "ui/widgets/Label.h"
#include "ui/widgets/PeopleList.h"
#include "ui/widgets/TextBox.h"

// Tab 2, screen 03: the search box, a row of tag chips and the grid of posts.
// With the box empty the grid shows every post this viewer may see (F2: Feed scope
// FEED_EVERYONE, so private accounts, blocks and mutes are respected), newest first.
// While text is typed (Q1, Q2) the results change at once: matching tags as chips
// (a chip opens the tag page), matching people (a row opens the profile; a society's
// row opens its society page, X5: "a society name opens the society page") and the
// posts whose caption matches. Every answer comes from SearchEngine; this screen
// only asks and shows. A tile opens the post.
// With the box empty it also shows your recent searches (Q3: a chip runs the search
// again, its x removes that one) and suggested people (Q4: people followed by the
// people you follow, with Follow). A search is remembered when Enter is pressed or
// one of its results is opened.
class ExploreScreen : public Screen {
private:
    TextBox searchBox;
    NewestFirst newest;
    Feed feed;
    ImageGrid grid;
    PeopleList people;
    IdList peopleFound;
    std::string tags[SearchEngine::MAX_TAGS];   // the tag chips' tags (lower case, no '#')
    Button tagChips[SearchEngine::MAX_TAGS];
    int tagCount;
    int chipsShown;            // the chips that fit on the row this frame
    std::string searchedFor;   // the text the results were made for
    Button recentButtons[SearchHistory::MAX_ITEMS];   // Q3
    IconButton recentRemove[SearchHistory::MAX_ITEMS];
    int recentShown;
    float recentLabelY;
    PeopleList suggestions;    // Q4
    IdList suggested;
    float suggestLabelY;
    float gridTop;             // where the grid starts this frame (for the empty message)

    static const int CHIP_HEIGHT = 34;
    static const int PEOPLE_ROWS = 3;   // at most this many people rows; the list scrolls for more
    static const int PEOPLE_ROW = 64;   // PeopleList's row height
    static const int SUGGESTION_ROWS = 2;
    static const int LABEL = 22;        // a small heading line

    bool searching() const { return !SearchText(searchedFor).isEmpty(); }

    float chipsHeight() const { return tagCount > 0 ? CHIP_HEIGHT + 12.0f : 0.0f; }

    float peopleHeight() const {
        if (!searching()) return 0.0f;
        int rows = peopleFound.size() < PEOPLE_ROWS ? peopleFound.size() : PEOPLE_ROWS;
        return rows * (float)PEOPLE_ROW + (rows > 0 ? 8.0f : 0.0f);
    }

    // Asks the search engine again when the text, the posts or the accounts changed.
    void refresh() {
        int viewer = context.session().currentUserId();
        std::string typed = searchBox.getText();
        if (typed == searchedFor && !feed.needsRebuild(context.posts(), context.users(), viewer)) return;
        SearchText query(typed);
        if (query.isEmpty()) feed.rebuild(context.posts(), context.users(), viewer, FEED_EVERYONE);
        else feed.rebuildFrom(context.search().findPosts(query, viewer), context.posts(), context.users(), viewer);
        peopleFound = context.search().findPeople(query, viewer);
        tagCount = context.search().findTags(query, viewer, tags);
        for (int i = 0; i < tagCount; i++) tagChips[i].setLabel("#" + tags[i]);
        suggested = context.search().suggestPeople(viewer);
        searchedFor = typed;
    }

    float suggestionsHeight() const {
        if (searching() || suggested.size() == 0) return 0.0f;
        int rows = suggested.size() < SUGGESTION_ROWS ? suggested.size() : SUGGESTION_ROWS;
        return LABEL + rows * (float)PEOPLE_ROW + 8.0f;
    }

    // Q3: the recent searches as chips, each with its own x, in rows that wrap. Returns the y below them.
    float updateRecent(Rectangle area, float y) {
        int me = context.session().currentUserId();
        recentShown = searching() ? 0 : context.search().recentCount(me);
        recentLabelY = y;
        if (recentShown == 0) return y;
        y += LABEL;
        float x = area.x + 16.0f;
        int clickedChip = -1;
        int removed = -1;
        for (int i = 0; i < recentShown; i++) {
            std::string text = context.search().recentAt(me, i);
            if (text.length() > 18) text = text.substr(0, 17) + ".";
            float width = (float)MeasureText(text.c_str(), Theme::FONT_SMALL) + 20.0f;
            if (x + width + 30.0f > area.x + area.width - 16.0f) {   // next row
                x = area.x + 16.0f;
                y += 38.0f;
            }
            recentButtons[i].setLabel(text).setTooltip("Search for this again");
            recentButtons[i].setBounds(Rectangle{ x, y, width, 30.0f });
            recentRemove[i].setBounds(Rectangle{ x + width + 2.0f, y + 2.0f, 26.0f, 26.0f });
            recentButtons[i].update();
            recentRemove[i].update();
            if (recentButtons[i].wasClicked()) clickedChip = i;
            if (recentRemove[i].wasClicked()) removed = i;
            x += width + 36.0f;
        }
        if (clickedChip >= 0) {
            std::string again = context.search().recentAt(me, clickedChip);
            searchBox.setText(again);
            context.search().remember(me, again);   // moves it to the front
        } else if (removed >= 0) {
            context.search().forgetRecent(me, removed);
        }
        return y + 42.0f;
    }

    // Q4: suggested people with a Follow button; a row opens the profile.
    void updateSuggestions(Rectangle area, float y) {
        suggestLabelY = y;
        suggestions.setBounds(Rectangle{ area.x, y + LABEL, area.width, suggestionsHeight() - LABEL - 8.0f });
        if (suggestionsHeight() == 0.0f) return;
        suggestions.update();
        int me = context.session().currentUserId();
        if (suggestions.acceptedId() != 0) {
            const Account* person = context.users().findById(suggestions.acceptedId());
            try {
                if (context.users().follow(me, suggestions.acceptedId()) == UserManager::FOLLOW_REQUESTED)
                    context.screens().showToast("Request sent");
                else if (person != nullptr)
                    context.screens().showToast("Following @" + person->getUsername());
            } catch (const ValidationException& e) {
                context.screens().showToast(e.what());
            }
        } else if (suggestions.clickedId() != 0) {
            context.requestProfile(suggestions.clickedId());
        }
    }

    // Q3: what was searched is remembered when one of its results is opened.
    void rememberSearch() {
        if (searching()) context.search().remember(context.session().currentUserId(), searchedFor);
    }

public:
    explicit ExploreScreen(AppContext& appContext)
        : Screen(appContext), searchBox("Search people, posts, #tags", 60), tagCount(0), chipsShown(0), searchedFor(""),
          recentShown(0), recentLabelY(0.0f), suggestLabelY(0.0f), gridTop(0.0f) {
        searchBox.setTooltip("Type to search; Enter keeps it in your recent searches");
        for (int i = 0; i < SearchHistory::MAX_ITEMS; i++) {
            recentButtons[i].setStyle(BUTTON_SECONDARY);
            recentRemove[i].setIcon(ICON_CLOSE).setTooltip("Remove from recent searches");
        }
        suggestions.setAnswerLabels("Follow", "");
        feed.setOrder(newest);
        for (int i = 0; i < SearchEngine::MAX_TAGS; i++) tagChips[i].setStyle(BUTTON_SECONDARY).setTooltip("Open the tag page");
    }

    std::string title() const override { return "Explore"; }
    bool hasBack() const override { return false; }

    void onShow() override {
        refresh();
        int viewer = context.session().currentUserId();
        grid.show(feed, context.users(), viewer, &context.images());
        people.show(peopleFound, context.users(), &context.images(), false);
        suggestions.show(suggested, context.users(), &context.images(), true);
    }

    void update(Rectangle area) override {
        searchBox.setBounds(Rectangle{ area.x + 16.0f, area.y + 16.0f, area.width - 32.0f, 44.0f });
        searchBox.update();
        if (searchBox.wasSubmitted()) context.search().remember(context.session().currentUserId(), searchBox.getText());
        onShow();

        float y = area.y + 72.0f;
        y = updateRecent(area, y);
        onShow();   // a recent search chip may have filled the box
        updateSuggestions(area, y);
        y += suggestionsHeight();
        // the chips that fit in one row, left to right
        float x = area.x + 16.0f;
        chipsShown = 0;
        for (int i = 0; i < tagCount; i++) {
            float width = (float)MeasureText(tagChips[i].getLabel().c_str(), Theme::FONT_NORMAL) + 24.0f;
            if (x + width > area.x + area.width - 16.0f) break;
            tagChips[i].setBounds(Rectangle{ x, y, width, (float)CHIP_HEIGHT });
            tagChips[i].update();
            x += width + 8.0f;
            chipsShown++;
        }
        y += chipsHeight();

        people.setBounds(Rectangle{ area.x, y, area.width, peopleHeight() });
        if (searching()) people.update();
        y += peopleHeight();

        grid.setBounds(Rectangle{ area.x, y, area.width, area.y + area.height - y });
        grid.update();
        if (grid.rightClickedId() != 0) PostMenu::open(context, grid.rightClickedId(), GetMousePosition());   // I6
        gridTop = y;

        if (grid.clickedPostId() != 0) {
            rememberSearch();
            context.screens().push(new PostDetailScreen(context, grid.clickedPostId()));
        }
        if (searching() && people.clickedId() != 0) {
            rememberSearch();
            const Account* person = context.users().findById(people.clickedId());
            if (person != nullptr && person->hasMembers()) context.screens().push(new SocietyScreen(context, person->getId()));
            else context.requestProfile(people.clickedId());
        }
        for (int i = 0; i < chipsShown; i++) {
            if (!tagChips[i].wasClicked()) continue;
            rememberSearch();
            context.screens().push(new TagScreen(context, tags[i]));
        }
    }

    void draw(Rectangle area) const override {
        const Theme& theme = Theme::get();
        searchBox.draw();
        if (recentShown > 0) {
            DrawText("Recent searches", (int)area.x + 16, (int)recentLabelY + 2, Theme::FONT_SMALL, theme.getMutedText());
            for (int i = 0; i < recentShown; i++) {
                recentButtons[i].draw();
                recentRemove[i].draw();
            }
        }
        if (suggestionsHeight() > 0.0f) {
            DrawText("Suggested for you", (int)area.x + 16, (int)suggestLabelY + 2, Theme::FONT_SMALL, theme.getMutedText());
            suggestions.draw();
        }
        for (int i = 0; i < chipsShown; i++) tagChips[i].draw();
        if (searching()) people.draw();
        if (feed.size() == 0) {
            float y = gridTop + 12.0f;
            const char* empty = "No posts match that.";
            if (!searching()) empty = "No public posts yet.";
            else if (peopleFound.size() == 0 && tagCount == 0) empty = "No people, posts or tags match that.";
            Label::drawWrapped(empty, (int)area.x + 24, (int)y, (int)area.width - 48, Theme::FONT_NORMAL,
                               Theme::get().getMutedText());
        }
        grid.draw();
    }
};

#endif
