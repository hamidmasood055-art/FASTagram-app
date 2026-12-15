#ifndef RECORD_H
#define RECORD_H

#include "core/Serializable.h"

// A model object stored in a .dat file. FileManager writes typeTag() before
// the object's own bytes; the tag tells the factory which class to create on load.
class Record : public Serializable {
public:
    virtual ~Record() {}
    virtual unsigned char typeTag() const = 0;
    virtual int getId() const = 0;
};

#endif
