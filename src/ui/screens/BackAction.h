#ifndef BACKACTION_H
#define BACKACTION_H

#include "core/Action.h"
#include "core/Navigator.h"

// Esc and the back arrow: return to the screen below.
class BackAction : public Action {
private:
    Navigator& navigator;

public:
    explicit BackAction(Navigator& nav) : navigator(nav) {}
    void execute() override { navigator.goBack(); }
    std::string label() const override { return "Back"; }
};

#endif
