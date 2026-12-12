#include "XG/ColorUtil.h"

#include <algorithm>

namespace XG {

void HSV2RGB(float& r, float& g, float& b, float h, float s, float v) {
    if (h == 1.0f) {
        h = 0.0f;
    }
    h *= 6.0f;
    int sector = static_cast<int>(h);
    float f = h - sector;
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    switch (sector) {
    case 0:
        r = v;
        g = t;
        b = p;
        break;
    case 1:
        r = q;
        g = v;
        b = p;
        break;
    case 2:
        r = p;
        g = v;
        b = t;
        break;
    case 3:
        r = p;
        g = q;
        b = v;
        break;
    case 4:
        r = t;
        g = p;
        b = v;
        break;
    case 5:
        r = v;
        g = p;
        b = q;
        break;
    }
}

void RGB2HSV(float& h, float& s, float& v, float r, float g, float b) {
    float maxValue = std::max(r, std::max(g, b));
    float minValue = std::min(r, std::min(g, b));
    float delta = maxValue - minValue;
    if (delta > 0.0f) {
        if (maxValue == r) {
            h = (g - b) / delta;
        } else if (maxValue == g) {
            h = (b - r) / delta + 2.0f;
        } else {
            h = (r - g) / delta + 4.0f;
        }
        if (h < 0.0f) {
            h += 6.0f;
        }
        h *= 1.0f / 6.0f;
    } else {
        h = 0.0f;
    }
    if (maxValue > 0.0f) {
        s = delta / maxValue;
    } else {
        s = 1.0f;
    }
    v = maxValue;
}

}  // namespace XG
