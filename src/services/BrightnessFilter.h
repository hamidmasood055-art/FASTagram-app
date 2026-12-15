#ifndef BRIGHTNESSFILTER_H
#define BRIGHTNESSFILTER_H

#include "services/Filter.h"

// Lighter (strength > 0) or darker (strength < 0): adds up to +/-128 to every colour.
class BrightnessFilter : public Filter {
protected:
    float minimumStrength() const override { return -1.0f; }

public:
    void operator()(Picture& picture) const override {
        float add = getStrength() * 128.0f;
        for (int y = 0; y < picture.getHeight(); y++) {
            for (int x = 0; x < picture.getWidth(); x++) {
                Color c = picture.getPixel(x, y);
                picture.setPixel(x, y, Color{ clampByte(c.r + add), clampByte(c.g + add), clampByte(c.b + add), c.a });
            }
        }
    }

    std::string label() const override { return "Brightness"; }
};

#endif
