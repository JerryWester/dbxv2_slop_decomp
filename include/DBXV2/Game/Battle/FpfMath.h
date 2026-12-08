#pragma once

#include "Eva/EmMath.h"

namespace XG {
namespace Eva {
struct Transform;
}

namespace Game {
namespace Battle {

void SetTransformFromMatrix(Eva::Transform* transform, const Eva::EmMatrix* matrix);
void SetRotationFromBasis(Eva::EmVector* rotation, const Eva::EmMatrix* basis);
Eva::EmMatrix* PostMultiplyMatrix(Eva::EmMatrix* matrix, const Eva::EmMatrix* rhs);
int VectorsDiffer(const Eva::EmVector* a, const Eva::EmVector* b);

template <bool yFirst>
__forceinline float NormalizeFpfAxis(Eva::EmVector& result, const float* axis) {
    const __m128 row = _mm_loadu_ps(axis);
    const __m128 y = _mm_shuffle_ps(row, row, _MM_SHUFFLE(1, 1, 1, 1));
    const __m128 z = _mm_shuffle_ps(row, row, _MM_SHUFFLE(2, 2, 2, 2));
    const __m128 xx = _mm_mul_ss(row, row);
    const __m128 yy = _mm_mul_ss(y, y);
    const __m128 xy = yFirst ? _mm_add_ss(yy, xx) : _mm_add_ss(xx, yy);
    const __m128 length = _mm_sqrt_ss(_mm_add_ss(xy, _mm_mul_ss(z, z)));
    result.v = row;
    if (_mm_cvtss_f32(length) > 0.0f) {
        const __m128 inverse = _mm_div_ss(_mm_set_ss(1.0f), length);
        result.v = _mm_mul_ps(row, _mm_shuffle_ps(inverse, inverse, 0));
    }
    return _mm_cvtss_f32(length);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
