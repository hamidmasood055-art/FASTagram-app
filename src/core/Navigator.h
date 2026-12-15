#ifndef NAVIGATOR_H
#define NAVIGATOR_H

// What code below the ui layer may ask the screen system to do.
// ScreenManager implements it; actions only see this interface, so they never
// include a ui header. (What a notification opens goes through ContentOpener.)
class Navigator {
public:
    virtual ~Navigator() {}
    virtual void goBack() = 0;
    virtual void openTab(int tabIndex) = 0;
};

#endif
