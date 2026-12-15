#ifndef STORYMANAGER_H
#define STORYMANAGER_H

#include <string>
#include "core/Event.h"
#include "core/EventBus.h"
#include "core/FileException.h"
#include "core/IdList.h"
#include "core/RecordSink.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/Account.h"
#include "models/Highlight.h"
#include "models/Story.h"
#include "services/FileManager.h"
#include "services/StoryFactory.h"
#include "services/UserManager.h"

// Owns every story and highlight and saves stories.dat (S1-S4, R5): the stories (with
// their viewers), then the highlights. Stories are kept in the order they were posted, so
// "newest first" is a loop from the end and nothing is sorted.
// THE story rule is canView(): the owner always; anyone else only if the owner lets them
// see content (Account::canViewContent, the same rule as the feed: private accounts A5,
// blocks R4) and the story is still active (S3) or kept in a highlight (R5).
// The row asks ownersWithStories() and hasUnseen() every frame with Time::now(), so a
// story leaves the row the moment its 24 hours are over, without a restart.
// Expired stories stay in the file: a highlight may keep them, and only their Ids are kept.
class StoryManager : public RecordSink {
private:
    FileManager& files;
    EventBus& events;
    const UserManager& users;   // not owned
    StoryFactory factory;
    Story** stories;            // owned: oldest first
    int storyCount;
    int storyCapacity;
    Highlight** highlights;     // owned: oldest first
    int highlightCount;
    int highlightCapacity;
    bool changed;
    int version;                // goes up on every change, so screens and ImageStore know
    std::string loadProblem;

    void touch() {
        changed = true;
        version++;
    }

    void addStory(Story* story) {
        if (storyCount == storyCapacity) {
            storyCapacity *= 2;
            Story** bigger = new Story*[storyCapacity];
            for (int i = 0; i < storyCount; i++) bigger[i] = stories[i];
            delete[] stories;
            stories = bigger;
        }
        stories[storyCount] = story;
        storyCount++;
    }

    void addHighlight(Highlight* highlight) {
        if (highlightCount == highlightCapacity) {
            highlightCapacity *= 2;
            Highlight** bigger = new Highlight*[highlightCapacity];
            for (int i = 0; i < highlightCount; i++) bigger[i] = highlights[i];
            delete[] highlights;
            highlights = bigger;
        }
        highlights[highlightCount] = highlight;
        highlightCount++;
    }

    void deleteAll() {
        for (int i = 0; i < storyCount; i++) delete stories[i];
        for (int i = 0; i < highlightCount; i++) delete highlights[i];
        storyCount = 0;
        highlightCount = 0;
        version++;
    }

    int storyIndex(int storyId) const {
        for (int i = 0; i < storyCount; i++)
            if (stories[i]->getId() == storyId) return i;
        return -1;
    }

    int highlightIndex(int highlightId) const {
        for (int i = 0; i < highlightCount; i++)
            if (highlights[i]->getId() == highlightId) return i;
        return -1;
    }

    bool inAnyHighlight(int storyId) const {
        for (int i = 0; i < highlightCount; i++)
            if (highlights[i]->holds(storyId)) return true;
        return false;
    }

    static std::string trimmed(const std::string& text) {
        size_t first = text.find_first_not_of(' ');
        if (first == std::string::npos) return "";
        size_t last = text.find_last_not_of(' ');
        return text.substr(first, last - first + 1);
    }

    // After stories.dat: every account named exists, Ids are unique, and a highlight keeps
    // only stories of its own owner.
    void checkLoaded() {
        IdList ids;
        for (int i = 0; i < storyCount && loadProblem.empty(); i++) {
            const Story& story = *stories[i];
            if (!ids.add(story.getId())) loadProblem = "two stories have Id " + std::to_string(story.getId());
            else if (users.findById(story.getOwnerId()) == nullptr)
                loadProblem = "story " + std::to_string(story.getId()) + " belongs to an account that does not exist";
            for (int v = 0; v < story.getViewers().size() && loadProblem.empty(); v++)
                if (users.findById(story.getViewers()[v]) == nullptr)
                    loadProblem = "story " + std::to_string(story.getId()) + " was seen by an account that does not exist";
        }
        IdList highlightIds;
        for (int i = 0; i < highlightCount && loadProblem.empty(); i++) {
            const Highlight& highlight = *highlights[i];
            if (!highlightIds.add(highlight.getId())) loadProblem = "two highlights have Id " + std::to_string(highlight.getId());
            else if (users.findById(highlight.getOwnerId()) == nullptr)
                loadProblem = "highlight " + std::to_string(highlight.getId()) + " belongs to an account that does not exist";
            for (int s = 0; s < highlight.getStories().size() && loadProblem.empty(); s++) {
                const Story* story = findStory(highlight.getStories()[s]);
                if (story == nullptr || story->getOwnerId() != highlight.getOwnerId())
                    loadProblem = "highlight " + std::to_string(highlight.getId()) + " keeps a story that is not its owner's";
            }
        }
    }

public:
    StoryManager(FileManager& fileManager, EventBus& eventBus, const UserManager& userManager)
        : files(fileManager), events(eventBus), users(userManager), stories(new Story*[8]), storyCount(0), storyCapacity(8),
          highlights(new Highlight*[4]), highlightCount(0), highlightCapacity(4), changed(false), version(0) {}

    StoryManager(const StoryManager&) = delete;
    StoryManager& operator=(const StoryManager&) = delete;

    ~StoryManager() {
        deleteAll();
        delete[] stories;
        delete[] highlights;
    }

    // ----- loading and saving -----

    void accept(Record* record) override {
        Story* story = dynamic_cast<Story*>(record);   // safe check: a story or a highlight?
        if (story != nullptr) {
            addStory(story);
            return;
        }
        Highlight* highlight = dynamic_cast<Highlight*>(record);
        if (highlight == nullptr) {
            delete record;
            throw FileException("stories.dat holds a record that is neither a story nor a highlight");
        }
        addHighlight(highlight);
    }

    // stories.dat (after users.dat); a record that names a missing account or story makes it
    // damaged: it is kept aside and the program starts without the stories.
    void load() {
        deleteAll();
        loadProblem = "";
        files.loadRecords("stories.dat", factory, *this);
        checkLoaded();
        if (!loadProblem.empty()) {
            std::string problem = loadProblem;
            loadProblem = "";
            deleteAll();
            std::string kept = files.keepDamagedCopy("stories.dat");
            throw FileException("stories.dat is damaged (" + problem + "). It was kept as " + kept
                                + " and the program starts without the stories.");
        }
        for (int i = 0; i < storyCount; i++) Story::raiseNextIdAbove(stories[i]->getId());
        for (int i = 0; i < highlightCount; i++) Highlight::raiseNextIdAbove(highlights[i]->getId());
        changed = false;
    }

    // The stories first, then the highlights that name them.
    void save() {
        int total = storyCount + highlightCount;
        Record** records = new Record*[total > 0 ? total : 1];
        for (int i = 0; i < storyCount; i++) records[i] = stories[i];
        for (int i = 0; i < highlightCount; i++) records[storyCount + i] = highlights[i];
        try {
            files.saveRecords("stories.dat", records, total);
        } catch (...) {
            delete[] records;
            throw;
        }
        delete[] records;
        changed = false;
    }

    void saveIfChanged() { if (changed) save(); }
    bool hasChanges() const { return changed; }
    void markChanged() { changed = true; }
    int getVersion() const { return version; }

    int size() const { return storyCount; }

    const Story& at(int index) const {
        if (index < 0 || index >= storyCount) throw ValidationException("story index out of range");
        return *stories[index];
    }

    const Story* findStory(int storyId) const {
        int index = storyIndex(storyId);
        return index < 0 ? nullptr : stories[index];
    }

    const Highlight* findHighlight(int highlightId) const {
        int index = highlightIndex(highlightId);
        return index < 0 ? nullptr : highlights[index];
    }

    // ----- posting (S1) -----

    // A new story from a picture already saved in resources/images/posts; returns its Id.
    int post(int ownerId, const std::string& imageName) {
        if (users.findById(ownerId) == nullptr) throw ValidationException("That account no longer exists");
        Story* story = new Story(ownerId, imageName);
        addStory(story);
        touch();
        events.publish(Event(EVENT_STORY_POSTED, ownerId));
        return story->getId();
    }

    // ----- the one visibility rule for stories -----

    bool canView(int storyId, int viewerId, const Time& now) const {
        const Story* story = findStory(storyId);
        const Account* viewer = users.findById(viewerId);
        if (story == nullptr || viewer == nullptr) return false;
        const Account* owner = users.findById(story->getOwnerId());
        if (owner == nullptr) return false;
        if (owner == viewer) return true;
        if (!owner->canViewContent(viewer)) return false;
        return story->isActive(now) || inAnyHighlight(storyId);
    }

    // ----- the story row (S1) -----

    // The people the viewer follows who have an active story the viewer may see, the one
    // with the newest story first (not the viewer: the row shows "Your story" itself).
    IdList ownersWithStories(int viewerId, const Time& now) const {
        IdList result;
        const Account* viewer = users.findById(viewerId);
        if (viewer == nullptr) return result;
        for (int i = storyCount - 1; i >= 0; i--) {
            int owner = stories[i]->getOwnerId();
            if (owner == viewerId || !viewer->isFollowing(owner) || !stories[i]->isActive(now)) continue;
            if (canView(stories[i]->getId(), viewerId, now)) result.add(owner);
        }
        return result;
    }

    bool hasActive(int ownerId, const Time& now) const {
        for (int i = 0; i < storyCount; i++)
            if (stories[i]->getOwnerId() == ownerId && stories[i]->isActive(now)) return true;
        return false;
    }

    // The ring: does any active story of this owner say it has not been seen by the viewer?
    // Each story answers for itself (isSeenBy); nothing is remembered here or in the row.
    bool hasUnseen(int ownerId, int viewerId, const Time& now) const {
        for (int i = 0; i < storyCount; i++) {
            const Story& story = *stories[i];
            if (story.getOwnerId() == ownerId && story.isActive(now) && !story.isSeenBy(viewerId)) return true;
        }
        return false;
    }

    // One owner's active stories, oldest first: the order the viewer plays them (S2).
    IdList activeStoriesOf(int ownerId, const Time& now) const {
        IdList result;
        for (int i = 0; i < storyCount; i++)
            if (stories[i]->getOwnerId() == ownerId && stories[i]->isActive(now)) result.add(stories[i]->getId());
        return result;
    }

    // Every story of one owner, active or expired, newest first (to choose a highlight's stories).
    IdList storiesOf(int ownerId) const {
        IdList result;
        for (int i = storyCount - 1; i >= 0; i--)
            if (stories[i]->getOwnerId() == ownerId) result.add(stories[i]->getId());
        return result;
    }

    // ----- seen and viewers (S1, S4) -----

    // The viewer has the story open: it remembers them (only when they may see it).
    void markSeen(int storyId, int viewerId, const Time& now) {
        if (!canView(storyId, viewerId, now)) return;
        if (stories[storyIndex(storyId)]->markSeenBy(viewerId)) touch();
    }

    // Who has seen the story, for its owner only; people blocked either way are left out (R4).
    IdList viewersOf(int storyId, int askerId) const {
        IdList result;
        const Story* story = findStory(storyId);
        const Account* asker = users.findById(askerId);
        if (story == nullptr || asker == nullptr || story->getOwnerId() != askerId) return result;
        for (int i = 0; i < story->getViewers().size(); i++) {
            const Account* person = users.findById(story->getViewers()[i]);
            if (person != nullptr && !person->isBlockedWith(*asker)) result.add(person->getId());
        }
        return result;
    }

    // ----- highlights (R5) -----

    // A new named circle keeping some of the owner's own stories (active or expired); returns its Id.
    int createHighlight(int ownerId, const std::string& typedName, const IdList& storyIds) {
        if (users.findById(ownerId) == nullptr) throw ValidationException("That account no longer exists");
        for (int i = 0; i < storyIds.size(); i++) {
            const Story* story = findStory(storyIds[i]);
            if (story == nullptr) throw ValidationException("That story no longer exists");
            if (story->getOwnerId() != ownerId) throw ValidationException("You can only keep your own stories");
        }
        Highlight* highlight = new Highlight(ownerId, trimmed(typedName), storyIds);   // checks the name and the list
        addHighlight(highlight);
        touch();
        return highlight->getId();
    }

    // One owner's highlights, oldest first.
    IdList highlightsOf(int ownerId) const {
        IdList result;
        for (int i = 0; i < highlightCount; i++)
            if (highlights[i]->getOwnerId() == ownerId) result.add(highlights[i]->getId());
        return result;
    }

    // The stories of a highlight this viewer may see, in the highlight's order.
    IdList highlightStories(int highlightId, int viewerId, const Time& now) const {
        IdList result;
        const Highlight* highlight = findHighlight(highlightId);
        if (highlight == nullptr) return result;
        for (int i = 0; i < highlight->getStories().size(); i++)
            if (canView(highlight->getStories()[i], viewerId, now)) result.add(highlight->getStories()[i]);
        return result;
    }

    // ----- pictures and deleted accounts (A6) -----

    bool usesPicture(const std::string& fileName) const {
        for (int i = 0; i < storyCount; i++)
            if (stories[i]->getImageName() == fileName) return true;
        return false;
    }

    // The account's stories and highlights go; it leaves the viewer list of everyone else's.
    void removeAllOf(int accountId) {
        bool any = false;
        int i = 0;
        while (i < highlightCount) {
            if (highlights[i]->getOwnerId() != accountId) {
                i++;
                continue;
            }
            delete highlights[i];
            for (int j = i; j < highlightCount - 1; j++) highlights[j] = highlights[j + 1];
            highlightCount--;
            any = true;
        }
        i = 0;
        while (i < storyCount) {
            if (stories[i]->getOwnerId() != accountId) {
                if (stories[i]->forgetViewer(accountId)) any = true;
                i++;
                continue;
            }
            delete stories[i];
            for (int j = i; j < storyCount - 1; j++) stories[j] = stories[j + 1];
            storyCount--;
            any = true;
        }
        if (any) touch();
    }
};

#endif
