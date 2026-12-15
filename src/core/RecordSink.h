#ifndef RECORDSINK_H
#define RECORDSINK_H

#include "core/Record.h"

// Receives the records FileManager loaded from a file. A manager implements it.
// accept() takes ownership: the sink must delete the record later.
class RecordSink {
public:
    virtual ~RecordSink() {}
    virtual void accept(Record* record) = 0;
};

#endif
