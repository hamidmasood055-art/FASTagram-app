#ifndef RECORDFACTORY_H
#define RECORDFACTORY_H

#include "core/Record.h"

// Turns a type tag read from a .dat file into a new, empty object of the right
// derived class (D1). Returns nullptr for a tag it does not know.
// The caller owns the returned object.
class RecordFactory {
public:
    virtual ~RecordFactory() {}
    virtual Record* create(unsigned char tag) const = 0;
};

#endif
