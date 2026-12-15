#ifndef FULLSCREENACTION_H
#define FULLSCREENACTION_H

#include "raylib.h"
#include "core/Action.h"

// F11: switch between a normal window and borderless full screen.
class FullscreenAction : public Action {
public:
    void execute() override { ToggleBorderlessWindowed(); }
    std::string label() const override { return "Full screen"; }
};

#endif
