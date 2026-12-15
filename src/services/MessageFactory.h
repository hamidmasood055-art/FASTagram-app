#ifndef MESSAGEFACTORY_H
#define MESSAGEFACTORY_H

#include "core/RecordFactory.h"
#include "models/Chat.h"
#include "models/PhotoMessage.h"
#include "models/SharedPostMessage.h"
#include "models/StoryReplyMessage.h"
#include "models/TextMessage.h"

// Creates empty records while messages.dat is loaded (D1): a chat (tag 9) and the
// message kinds (1 Text, 2 Photo, 3 SharedPost (I4), 4 StoryReply (S4)).
// The only place that turns a tag into a message class.
class MessageFactory : public RecordFactory {
public:
    Record* create(unsigned char tag) const override {
        switch (tag) {
            case Chat::TAG:         return new Chat();
            case TextMessage::TAG:  return new TextMessage();
            case PhotoMessage::TAG: return new PhotoMessage();
            case SharedPostMessage::TAG: return new SharedPostMessage();
            case StoryReplyMessage::TAG: return new StoryReplyMessage();
            default:                return nullptr;
        }
    }
};

#endif
