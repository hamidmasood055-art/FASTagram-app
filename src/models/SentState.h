#ifndef SENTSTATE_H
#define SENTSTATE_H

#include "core/Icons.h"
#include "core/Theme.h"
#include "models/DeliveredState.h"
#include "models/DeliveryState.h"

// Every new message starts here (M3): written and saved, not yet with the other
// person. One grey tick; next is Delivered.
class SentState : public DeliveryState {
public:
    static const int STEP = 1;

    int step() const override { return STEP; }
    std::string label() const override { return "Sent"; }
    DeliveryState* next() const override { return new DeliveredState(); }

    void drawTicks(Vector2 at) const override { Icons::draw(ICON_CHECK, at, 10.0f, Theme::get().getMutedText()); }
};

#endif
