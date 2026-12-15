#ifndef EVENTBUS_H
#define EVENTBUS_H

#include "core/Event.h"
#include "core/EventListener.h"

// Passes each published event to every subscribed listener (observer pattern).
// Owned by Application. PostManager publishes; the listeners (Step 11) are
// owned elsewhere, so this list does not own them and never deletes them.
class EventBus {
private:
    EventListener** listeners;   // the array is owned, the listeners are not
    int count;
    int capacity;

    void grow() {
        int newCapacity = capacity * 2;
        EventListener** bigger = new EventListener*[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = listeners[i];
        delete[] listeners;
        listeners = bigger;
        capacity = newCapacity;
    }

public:
    EventBus() : listeners(new EventListener*[4]), count(0), capacity(4) {}

    EventBus(const EventBus&) = delete;
    EventBus& operator=(const EventBus&) = delete;

    ~EventBus() { delete[] listeners; }

    // Adding the same listener twice does nothing.
    void subscribe(EventListener& listener) {
        for (int i = 0; i < count; i++)
            if (listeners[i] == &listener) return;
        if (count == capacity) grow();
        listeners[count] = &listener;
        count++;
    }

    void unsubscribe(EventListener& listener) {
        for (int i = 0; i < count; i++) {
            if (listeners[i] == &listener) {
                for (int j = i; j < count - 1; j++) listeners[j] = listeners[j + 1];
                count--;
                return;
            }
        }
    }

    int listenerCount() const { return count; }

    void publish(const Event& event) const {
        for (int i = 0; i < count; i++) listeners[i]->onEvent(event);
    }
};

#endif
