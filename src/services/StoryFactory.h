#ifndef STORYFACTORY_H
#define STORYFACTORY_H

#include "core/RecordFactory.h"
#include "models/Highlight.h"
#include "models/Story.h"

// Creates empty records while stories.dat is loaded (D1): 1 Story, 2 Highlight (R5).
// The only place that turns a stories.dat tag into a class.
class StoryFactory : public RecordFactory {
public:
    Record* create(unsigned char tag) const override {
        switch (tag) {
            case Story::TAG:     return new Story();
            case Highlight::TAG: return new Highlight();
            default:             return nullptr;
        }
    }
};

#endif
