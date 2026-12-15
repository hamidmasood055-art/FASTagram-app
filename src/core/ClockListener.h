#ifndef CLOCKLISTENER_H
#define CLOCKLISTENER_H

#include "core/Time.h"

// Anything that changes with time implements this and subscribes to the Clock:
// scheduled and time-capsule posts (P10, X7), the usage reminder (T5).
// now = the time of day (the same clock as every time label, P7);
// runSeconds = how long the program has been running.
class ClockListener {
public:
    virtual ~ClockListener() {}
    virtual void onTick(const Time& now, double runSeconds) = 0;
};

#endif
