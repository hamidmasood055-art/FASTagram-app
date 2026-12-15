#ifndef EVENTLISTENER_H
#define EVENTLISTENER_H

#include "core/Event.h"

// Anything that wants to hear about events implements this and subscribes to
// the EventBus. The one who raises an event never needs to know who listens.
class EventListener {
public:
    virtual ~EventListener() {}
    virtual void onEvent(const Event& event) = 0;
};

#endif
