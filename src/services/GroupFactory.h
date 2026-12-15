#ifndef GROUPFACTORY_H
#define GROUPFACTORY_H

#include "core/RecordFactory.h"
#include "models/Collection.h"
#include "models/SocietyMembers.h"
#include "models/StudyGroup.h"

// Creates empty groups while groups.dat is loaded (D1): 1 SocietyMembers,
// 2 StudyGroup, 3 Collection (P8: saved posts). The only place that turns a
// group tag into a class.
class GroupFactory : public RecordFactory {
public:
    Record* create(unsigned char tag) const override {
        switch (tag) {
            case SocietyMembers::TAG: return new SocietyMembers();
            case StudyGroup::TAG:     return new StudyGroup();
            case Collection::TAG:     return new Collection();
            default:                  return nullptr;
        }
    }
};

#endif
