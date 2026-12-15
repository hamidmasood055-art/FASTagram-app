#ifndef CONTRASTFILTER_H
#define CONTRASTFILTER_H

#include "services/Filter.h"

// More contrast (strength > 0) pushes colours away from middle grey (128);
// less contrast (strength < 0) pulls them towards it.
class ContrastFilter : public Filter {
protected:
    float minimumStrength() const override { return -1.0f; }

public:
    void operator()(Picture& picture) const override {
        float factor = 1.0f + getStrength();   // 0 (flat grey) .. 2 (double contrast)
        for (int y = 0; y < picture.getHeight(); y++) {
            for (int x = 0; x < picture.getWidth(); x++) {
                Color c = picture.getPixel(x, y);
                picture.setPixel(x, y, Color{ clampByte((c.r - 128.0f) * factor + 128.0f), clampByte((c.g - 128.0f) * factor + 128.0f),
                                              clampByte((c.b - 128.0f) * factor + 128.0f), c.a });
            }
        }
    }

    std::string label() const override { return "Contrast"; }
};

#endif
