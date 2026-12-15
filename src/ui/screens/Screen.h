#ifndef SCREEN_H
#define SCREEN_H

#include <string>
#include "raylib.h"
#include "ui/screens/AppContext.h"

// Base of every screen (F3). ScreenManager draws the shared frame (top bar,
// bottom bar, back arrow) around it and calls update() and draw() with the
// content area, so every screen inherits the same frame and back behaviour.
class Screen {
protected:
    AppContext& context;

public:
    explicit Screen(AppContext& appContext) : context(appContext) {}

    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;
    virtual ~Screen() {}   // ScreenManager deletes screens through Screen*

    virtual std::string title() const = 0;
    virtual bool hasBack() const { return true; }          // tab screens and Login return false
    virtual bool showsTopBar() const { return true; }      // Login and the story viewer return false
    virtual bool showsBottomBar() const { return true; }   // screens outside the main window return false
    // Room the screen keeps at its own bottom (a message box): the undo bar sits above it (M4).
    virtual float undoBarInset() const { return 0.0f; }

    // Called each time the screen comes to the front (refresh data here).
    virtual void onShow() {}

    virtual void update(Rectangle area) = 0;
    virtual void draw(Rectangle area) const = 0;
};

#endif
