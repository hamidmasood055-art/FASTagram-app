#ifndef SEARCHHISTORY_H
#define SEARCHHISTORY_H

#include <string>
#include "core/SearchText.h"
#include "core/ValidationException.h"

// One person's recent searches (Q3), newest first. The list bounds itself: it holds at
// most MAX_ITEMS, and remembering one more drops the oldest, so it can never grow without
// limit. The same search twice (ignoring capitals, spaces and a leading # or @, which is
// how SearchText reads it) is kept once, moved to the front. Items are removed one by one.
// Kept by SearchEngine while the program runs (handbook section 5 lists no file for it).
class SearchHistory {
public:
    static const int MAX_ITEMS = 10;

private:
    int ownerId;
    std::string items[MAX_ITEMS];   // as typed (outer spaces removed); [0] = newest
    int count;

    static std::string trimmed(const std::string& text) {
        size_t first = text.find_first_not_of(' ');
        if (first == std::string::npos) return "";
        size_t last = text.find_last_not_of(' ');
        return text.substr(first, last - first + 1);
    }

    static bool sameSearch(const std::string& a, const std::string& b) {
        return SearchText(a).getText() == SearchText(b).getText();
    }

    void removeAt(int index) {
        for (int i = index; i < count - 1; i++) items[i] = items[i + 1];
        count--;
    }

public:
    explicit SearchHistory(int owner) : ownerId(owner), count(0) {}

    int getOwnerId() const { return ownerId; }
    int size() const { return count; }

    const std::string& at(int index) const {
        if (index < 0 || index >= count) throw ValidationException("search history index out of range");
        return items[index];
    }

    // Puts a search at the front. Empty text is not remembered.
    void remember(const std::string& typed) {
        std::string text = trimmed(typed);
        if (SearchText(text).isEmpty()) return;
        for (int i = 0; i < count; i++) {
            if (sameSearch(items[i], text)) {
                removeAt(i);
                break;
            }
        }
        if (count == MAX_ITEMS) count--;   // the oldest falls off: the list never passes MAX_ITEMS
        for (int i = count; i > 0; i--) items[i] = items[i - 1];
        items[0] = text;
        count++;
    }

    // Removes one item (Q3: "cleared item by item"); false if there is no such item.
    bool forget(int index) {
        if (index < 0 || index >= count) return false;
        removeAt(index);
        return true;
    }
};

#endif
