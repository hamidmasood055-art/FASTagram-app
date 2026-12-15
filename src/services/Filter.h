#ifndef FILTER_H
#define FILTER_H

#include <string>
#include "core/Picture.h"

// An image filter (C4): a small object called like a function,
// filter(picture), that changes the picture's pixels. The editor holds
// several and does not care which kinds they are. Strength 0 = no change.
class Filter {
private:
    float strength;

protected:
    // The lowest strength this filter accepts (-1 for filters that can go both ways).
    virtual float minimumStrength() const { return 0.0f; }

    static unsigned char clampByte(float value) {
        if (value < 0.0f) return 0;
        if (value > 255.0f) return 255;
        return (unsigned char)(value + 0.5f);
    }

public:
    Filter() : strength(0.0f) {}
    virtual ~Filter() {}

    // Returns *this so a filter can be set up in one chained line.
    Filter& setStrength(float value) {
        float low = minimumStrength();
        strength = value < low ? low : (value > 1.0f ? 1.0f : value);
        return *this;
    }

    float getStrength() const { return strength; }
    bool isActive() const { return strength != 0.0f; }

    virtual void operator()(Picture& picture) const = 0;
    virtual std::string label() const = 0;
};

#endif
