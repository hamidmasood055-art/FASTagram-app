#ifndef GRAYSCALEFILTER_H
#define GRAYSCALEFILTER_H

#include "services/Filter.h"

// Moves each pixel towards its grey value (strength 1 = fully grey).
class GrayscaleFilter : public Filter {
public:
    void operator()(Picture& picture) const override {
        float s = getStrength();
        for (int y = 0; y < picture.getHeight(); y++) {
            for (int x = 0; x < picture.getWidth(); x++) {
                Color c = picture.getPixel(x, y);
                float grey = 0.299f * c.r + 0.587f * c.g + 0.114f * c.b;   // how bright the eye sees each colour
                picture.setPixel(x, y, Color{ clampByte(c.r + (grey - c.r) * s), clampByte(c.g + (grey - c.g) * s),
                                              clampByte(c.b + (grey - c.b) * s), c.a });
            }
        }
    }

    std::string label() const override { return "Grayscale"; }
};

#endif
