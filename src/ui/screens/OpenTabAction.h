#ifndef OPENTABACTION_H
#define OPENTABACTION_H

#include <string>
#include "core/Action.h"
#include "core/Navigator.h"

// Opens one of the five tabs. The bottom bar's buttons use these, and the
// New post one is also bound to Ctrl+N.
class OpenTabAction : public Action {
private:
    Navigator& navigator;
    int tab;
    std::string name;

public:
    OpenTabAction(Navigator& nav, int tabIndex, const std::string& tabName) : navigator(nav), tab(tabIndex), name(tabName) {}
    void execute() override { navigator.openTab(tab); }
    std::string label() const override { return name; }
};

#endif
