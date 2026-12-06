#pragma once
#include <xmmintrin.h>

namespace XG {

// Packed 0xAARRGGBB color passed by value.
struct Color {
    unsigned int value;
};

// Plain floats: copies of these use unaligned moves in the original.
struct Vector4 {
    float x, y, z, w;
};

struct Matrix4 {
    float m[4][4];
};

}  // namespace XG
