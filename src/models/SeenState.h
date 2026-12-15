#ifndef SEENSTATE_H
#define SEENSTATE_H

#include "core/Icons.h"
#include "core/Theme.h"
#include "models/DeliveryState.h"

// The other person opened the chat (M3). The last state: two ticks in the accent colour.
class SeenState : public DeliveryState {
public:
    static const int STEP = 3;

    int step() const override { return STEP; }
    std::string label() const override { return "Seen"; }
    DeliveryState* next() const override { return nullptr; }

    void drawTicks(Vector2 at) const override {
        Color color = Theme::get().getAccent();
        Icons::draw(ICON_CHECK, Vector2{ at.x - 3.0f, at.y }, 10.0f, color);
        Icons::draw(ICON_CHECK, Vector2{ at.x + 3.0f, at.y }, 10.0f, color);
    }
};

#endif
