#ifndef PENDINGREPLY_H
#define PENDINGREPLY_H

#include <string>

// A reply the practice partner (M6) will send a little later: which chat, which
// bot, what it says, and when (seconds on the clock ChatManager is given).
// A small value class kept by ChatManager; not saved (a reply still waiting when
// the program closes is simply not sent).
class PendingReply {
private:
    int chatId;
    int botId;
    std::string text;
    double due;

public:
    PendingReply() : chatId(0), botId(0), text(""), due(0.0) {}
    PendingReply(int chat, int bot, const std::string& words, double when) : chatId(chat), botId(bot), text(words), due(when) {}

    int getChatId() const { return chatId; }
    int getBotId() const { return botId; }
    const std::string& getText() const { return text; }
    bool isDue(double now) const { return now >= due; }
};

#endif
