#ifndef CLOCK_H
#define CLOCK_H

#include "core/ClockListener.h"
#include "core/Time.h"

// The program clock: once a second it announces the time to every listener
// (observer pattern, like EventBus). Owned by Application, which gives it the
// time every frame; the listeners are owned elsewhere, so it never deletes them.
// Listeners learn about time on a tick, so nothing has to ask every post or
// setting on every frame.
class Clock {
private:
    ClockListener** listeners;   // the array is owned, the listeners are not
    int count;
    int capacity;
    Time lastTick;               // the second of the last tick (Time(0) = none yet)

    void grow() {
        int newCapacity = capacity * 2;
        ClockListener** bigger = new ClockListener*[newCapacity];
        for (int i = 0; i < count; i++) bigger[i] = listeners[i];
        delete[] listeners;
        listeners = bigger;
        capacity = newCapacity;
    }

public:
    Clock() : listeners(new ClockListener*[4]), count(0), capacity(4) {}

    Clock(const Clock&) = delete;
    Clock& operator=(const Clock&) = delete;

    ~Clock() { delete[] listeners; }

    // Adding the same listener twice does nothing.
    void subscribe(ClockListener& listener) {
        for (int i = 0; i < count; i++)
            if (listeners[i] == &listener) return;
        if (count == capacity) grow();
        listeners[count] = &listener;
        count++;
    }

    int listenerCount() const { return count; }

    // Called every frame; ticks only when a new second has started. Returns true if it ticked.
    bool update(const Time& now, double runSeconds) {
        if (now == lastTick) return false;
        lastTick = now;
        for (int i = 0; i < count; i++) listeners[i]->onTick(now, runSeconds);
        return true;
    }
};

#endif
