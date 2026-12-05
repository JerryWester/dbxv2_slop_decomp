#pragma once
#include <xmmintrin.h>

namespace XG {

// Packed 0xAARRGGBB color passed by value.
struct Color {
    unsigned int value;
};

struct Vector4 {
    union {
        __m128 v;
        struct { float x, y, z, w; };
    };
};

struct Matrix4 {
    union {
        __m128 r[4];
        float m[4][4];
    };
};

}  // namespace XG
