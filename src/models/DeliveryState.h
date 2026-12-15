#ifndef DELIVERYSTATE_H
#define DELIVERYSTATE_H

#include <string>
#include "raylib.h"

// Where a message is on its way (M3): Sent, then Delivered, then Seen. Each state
// is its own class and decides what is drawn (the ticks and the word under the
// newest message); the chat screen never asks which state it holds.
// A message owns exactly one state and swaps it for next() when it moves on.
class DeliveryState {
public:
    virtual ~DeliveryState() {}

    // 1 Sent, 2 Delivered, 3 Seen: the order of the states, and the byte saved in messages.dat.
    virtual int step() const = 0;
    virtual std::string label() const = 0;

    // A new object for the state after this one; nullptr when this is the last one.
    virtual DeliveryState* next() const = 0;

    // The ticks beside a message the viewer sent; `at` is the middle of the ticks.
    virtual void drawTicks(Vector2 at) const = 0;
};

#endif
