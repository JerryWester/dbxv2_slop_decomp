#pragma once
#include <xmmintrin.h>

namespace XG {

// Packed 0xAARRGGBB color passed by value.
// The byte members are a GUESS: FrameworkCore::vf06 (0x1800c0b30) and
// DrawUtil::DrawAxis (0x1800ee910) write a color byte by byte, while
// DeviceBase::Clear (0x1800e5c80) takes the whole value apart with shifts.
struct Color {
    union {
        unsigned int value;
        struct {
            unsigned char b, g, r, a;
        };
    };
};

// Plain floats: copies of these use unaligned moves in the original.
struct Vector4 {
    float x, y, z, w;
};

struct Matrix4 {
    float m[4][4];
};

}  // namespace XG
