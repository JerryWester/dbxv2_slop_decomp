#pragma once
// The scalar product of a vector and a matrix as the map code writes it out.
// GUESS: names and place. The parts are read from a copy that was loaded
// unaligned; 0x14030b230 and the bounds tests of XG::MapShadow need that form.
#include <xmmintrin.h>

#include "Eva/EmMath.h"

namespace XG {

// Loads the vector unaligned and reads its parts from a copy.
struct Packed {
    explicit Packed(const Eva::EmVector& p) { v = _mm_loadu_ps(&p.x); }
    __m128 v;
};

inline float PartX(Packed p) { return p.v.m128_f32[0]; }
inline float PartY(Packed p) { return p.v.m128_f32[1]; }
inline float PartZ(Packed p) { return p.v.m128_f32[2]; }
inline float PartW(Packed p) { return p.v.m128_f32[3]; }

// The position without a homogeneous coordinate.
inline Eva::EmVector TransformPoint(const Eva::EmVector& p, const Eva::EmMatrix& m) {
    Packed q(p);
    Eva::EmVector r;
    r.v = _mm_setr_ps(PartX(q) * m.m[0][0] + PartY(q) * m.m[1][0] + PartZ(q) * m.m[2][0] + m.m[3][0],
                      PartX(q) * m.m[0][1] + PartY(q) * m.m[1][1] + PartZ(q) * m.m[2][1] + m.m[3][1],
                      PartX(q) * m.m[0][2] + PartY(q) * m.m[1][2] + PartZ(q) * m.m[2][2] + m.m[3][2],
                      PartX(q) * m.m[0][3] + PartY(q) * m.m[1][3] + PartZ(q) * m.m[2][3] + m.m[3][3]);
    return r;
}

inline Eva::EmVector TransformVector4(const Eva::EmVector& p, const Eva::EmMatrix& m) {
    Packed q(p);
    Eva::EmVector r;
    r.v = _mm_setr_ps(PartX(q) * m.m[0][0] + PartY(q) * m.m[1][0] + PartZ(q) * m.m[2][0] + PartW(q) * m.m[3][0],
                      PartX(q) * m.m[0][1] + PartY(q) * m.m[1][1] + PartZ(q) * m.m[2][1] + PartW(q) * m.m[3][1],
                      PartX(q) * m.m[0][2] + PartY(q) * m.m[1][2] + PartZ(q) * m.m[2][2] + PartW(q) * m.m[3][2],
                      PartX(q) * m.m[0][3] + PartY(q) * m.m[1][3] + PartZ(q) * m.m[2][3] + PartW(q) * m.m[3][3]);
    return r;
}

// 0x14030b230: the same with all four parts, not inlined. Returns `output`.
Eva::EmVector* sub_14030b230(const Eva::EmVector& input, Eva::EmVector& output, const Eva::EmMatrix& matrix);

}  // namespace XG
