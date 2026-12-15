#ifndef BLURFILTER_H
#define BLURFILTER_H

#include "services/Filter.h"

// A box blur: each pixel becomes the average of its neighbours. Done in two
// passes (across, then down), which gives the same result as averaging a
// square but is much faster. The radius grows with the picture's width, so
// the small preview and the full picture look equally blurred.
class BlurFilter : public Filter {
private:
    // One pass. horizontal: average along rows; otherwise along columns.
    static void pass(const Picture& source, Picture& target, int radius, bool horizontal) {
        int width = source.getWidth();
        int height = source.getHeight();
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                float r = 0, g = 0, b = 0, a = 0;
                int used = 0;
                for (int k = -radius; k <= radius; k++) {
                    int sx = horizontal ? x + k : x;
                    int sy = horizontal ? y : y + k;
                    if (sx < 0 || sy < 0 || sx >= width || sy >= height) continue;
                    Color c = source.getPixel(sx, sy);
                    r += c.r; g += c.g; b += c.b; a += c.a;
                    used++;
                }
                target.setPixel(x, y, Color{ clampByte(r / used), clampByte(g / used), clampByte(b / used), clampByte(a / used) });
            }
        }
    }

public:
    int radiusFor(int width) const { return (int)(getStrength() * width / 80.0f + 0.5f); }

    void operator()(Picture& picture) const override {
        int radius = radiusFor(picture.getWidth());
        if (radius < 1) return;
        Picture across = picture;           // deep copies (rule of three): the passes read one and write the other
        pass(picture, across, radius, true);
        pass(across, picture, radius, false);
    }

    std::string label() const override { return "Blur"; }
};

#endif
