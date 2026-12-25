#include "Eva/EmMath.h"
#include <math.h>

// Rotation helpers of the particle nodes and the trace engine.
// GUESS: the names, and that the two functions are a file of their own.
namespace XG {
namespace Eva {

// Turns about x, then y, then z; angles in radians, for row vectors.
// NON_MATCHING: the game copies the rows 1 and 3 of the identity matrix with movdqa.
void MatrixFromAngles(EmMatrix* out, float x, float y, float z) {
    *out = EmMathConst::mIdentity;
    const float sx = sinf(x);
    const float cx = cosf(x);
    const float sy = sinf(y);
    const float cy = cosf(y);
    const float sz = sinf(z);
    const float cz = cosf(z);
    out->m[0][0] = cz * cy;
    out->m[0][1] = sz * cy;
    out->m[0][2] = -sy;
    out->m[1][0] = sy * sx * cz - sz * cx;
    out->m[1][1] = sy * sx * sz + cz * cx;
    out->m[1][2] = cy * sx;
    out->m[2][0] = sy * cx * cz + sz * sx;
    out->m[2][1] = sz * sy * cx - cz * sx;
    out->m[2][2] = cy * cx;
}

// The rotation that turns from into to, both of length 1: the quaternion of from
// and the direction halfway between them.
// NON_MATCHING: the game reads the parts of half from the stack again after the
// test for zero, our build keeps them in registers.
void QuatFromTo(EmQuat* out, const EmVector* from, const EmVector* to) {
    EmVector half = *from + *to;
    const float length = sqrtf((half.y * half.y + half.x * half.x) + half.z * half.z);
    if (length != 0.0f) half.v = _mm_mul_ps(half.v, _mm_set1_ps(1.0f / length));
    out->v = _mm_setr_ps(from->y * half.z - from->z * half.y,
                         from->z * half.x - from->x * half.z,
                         from->x * half.y - from->y * half.x,
                         (from->x * half.x + from->y * half.y) + from->z * half.z);
}

}  // namespace Eva
}  // namespace XG
