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

// Four values in one __m128 (elapsed time and the like).
struct EmTuple {
    union {
        __m128 v;
        struct { float x, y, z, w; };
    };
};

struct EmMatrix {
    EmMatrix() {}
    EmMatrix& operator*=(const EmMatrix& rhs);  // this = this * rhs (sub_18000f8e0)
    void Inverse(const EmMatrix& src);          // sub_18001f520 in render_pass_x64
    union {
        __m128 r[4];
        float m[4][4];
    };

    // A row read as an EmVector (copies with movdqa stores).
    const EmVector& Row(int i) const { return *reinterpret_cast<const EmVector*>(&r[i]); }
    EmVector& Row(int i) { return *reinterpret_cast<EmVector*>(&r[i]); }
};

// A rotation quaternion. Copies of it are plain movaps.
struct EmQuat {
    union {
        __m128 v;
        struct { float x, y, z, w; };
    };

    // Defined in Eva/TransformMath. The target code only matches as members
    // (the compiler treats this differently from a pointer argument).
    EmQuat& operator*=(const EmQuat& rhs);       // this = this * rhs (sub_1800115e0)
    void FromEuler(float x, float y, float z);   // radians (sub_180038120); GUESS: name
};

// GUESS: EmVector arithmetic is written with operators.
inline EmVector operator-(const EmVector& a) { return EmVector(-a.x, -a.y, -a.z, -a.w); }
inline EmVector operator+(const EmVector& a, const EmVector& b) { EmVector r; r.v = _mm_add_ps(a.v, b.v); return r; }
inline EmVector operator-(const EmVector& a, const EmVector& b) { EmVector r; r.v = _mm_sub_ps(a.v, b.v); return r; }
inline EmVector operator*(const EmVector& a, const EmVector& b) { EmVector r; r.v = _mm_mul_ps(a.v, b.v); return r; }
inline EmVector operator/(const EmVector& a, const EmVector& b) { EmVector r; r.v = _mm_div_ps(a.v, b.v); return r; }

struct XGCORE_API EmMathConst {
public:
    static const EmVector& vZero;
    static const EmVector& vX;
    static const EmVector& vY;
    static const EmVector& vZ;
    static const EmVector& vOne;
    static const EmVector& vW;
    static const EmVector& vUp;
    static const EmQuat& qIdentity;
    static const EmColor& cZero;
    static const EmColor& cOne;
    static const EmMatrix mIdentity;
    static const EmMatrix mZero;
};

class EmLight;
class EmCamera;
class EmTextureContainer;
class EmMaterialContainer;

}  // namespace Eva
}  // namespace XG
