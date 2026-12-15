#ifndef DELIVEREDSTATE_H
#define DELIVEREDSTATE_H

#include "core/Icons.h"
#include "core/Theme.h"
#include "models/DeliveryState.h"
#include "models/SeenState.h"

// The message reached the other person: they logged in, opened their chat list,
// or are the always-there practice partner (M3). Two grey ticks; next is Seen.
class DeliveredState : public DeliveryState {
public:
    static const int STEP = 2;

    int step() const override { return STEP; }
    std::string label() const override { return "Delivered"; }
    DeliveryState* next() const override { return new SeenState(); }

    void drawTicks(Vector2 at) const override {
        Color color = Theme::get().getMutedText();
        Icons::draw(ICON_CHECK, Vector2{ at.x - 3.0f, at.y }, 10.0f, color);
        Icons::draw(ICON_CHECK, Vector2{ at.x + 3.0f, at.y }, 10.0f, color);
    }
};

#endif
