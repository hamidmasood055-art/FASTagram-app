#ifndef OPENWEBLINKACTION_H
#define OPENWEBLINKACTION_H

#include <string>
#include "raylib.h"
#include "core/Action.h"

// B8: opens a web address from a caption in the browser, after the dialog was confirmed.
// TextParser lets only harmless characters into an address, and raylib's OpenURL checks
// once more that it starts with http:// or https://.
class OpenWebLinkAction : public Action {
private:
    std::string address;

public:
    explicit OpenWebLinkAction(const std::string& webAddress) : address(webAddress) {}

    void execute() override { OpenURL(address.c_str()); }
    std::string label() const override { return "Open link"; }
};

#endif
