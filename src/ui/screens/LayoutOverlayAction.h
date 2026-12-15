#ifndef LAYOUTOVERLAYACTION_H
#define LAYOUTOVERLAYACTION_H

#include "core/Action.h"
#include "ui/widgets/Widget.h"

// F1: outline every widget and the content area, to check the layout.
class LayoutOverlayAction : public Action {
public:
    void execute() override { Widget::toggleLayoutOverlay(); }
    std::string label() const override { return "Layout overlay"; }
};

#endif
