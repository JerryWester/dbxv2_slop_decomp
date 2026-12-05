#pragma once
#include <xmmintrin.h>
#include "XG/Api.h"

namespace XG {
namespace Eva {

// The copies in render_pass (movaps load, movdqa store, even through an
// indexed address) show these hold an __m128.
struct EmVector {
    EmVector() {}
    EmVector(float x_, float y_, float z_, float w_) { v = _mm_setr_ps(x_, y_, z_, w_); }
    void Set(float x_, float y_, float z_, float w_) { v = _mm_setr_ps(x_, y_, z_, w_); }

    union {
        __m128 v;
        struct { float x, y, z, w; };
    };
};

struct EmColor {
    void Set(float r_, float g_, float b_, float a_) { r = r_; g = g_; b = b_; a = a_; }
    union {
        __m128 v;
        struct { float r, g, b, a; };
    };
};

struct __declspec(align(16)) EmMatrix {
    float m[4][4];
};

class EmLight;
class EmCamera;
class EmTextureContainer;

}  // namespace Eva
}  // namespace XG
