#ifndef DOUBLECLICK_H
#define DOUBLECLICK_H

#include "raylib.h"

// Tells a double click from a single click on the same thing (I1: double-click
// a picture to like it). A single click is only reported once the double-click
// time has passed without a second click, so one click never does both things.
// The time is passed in (GetTime() in the app).
class DoubleClick {
private:
    int pendingId;        // what was clicked once (0 = nothing waiting)
    double pendingTime;
    Vector2 point;        // where that click was

public:
    static constexpr double GAP_SECONDS = 0.4;   // Windows allows 0.5; shorter feels quicker when opening a post

    DoubleClick() : pendingId(0), pendingTime(0.0), point{ 0.0f, 0.0f } {}

    // A click on thing `id`. Returns true if it completes a double click.
    bool click(int id, double now, Vector2 where) {
        if (pendingId == id && now - pendingTime <= GAP_SECONDS) {
            pendingId = 0;
            return true;
        }
        pendingId = id;
        pendingTime = now;
        point = where;
        return false;
    }

    // The thing whose single click is now certain, once; 0 if none yet.
    int takeSingle(double now) {
        if (pendingId == 0 || now - pendingTime <= GAP_SECONDS) return 0;
        int id = pendingId;
        pendingId = 0;
        return id;
    }

    Vector2 getPoint() const { return point; }   // where the waiting single click was
};

#endif
