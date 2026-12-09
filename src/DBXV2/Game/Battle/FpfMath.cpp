#include "Game/Battle/FpfMath.h"

#include "Eva/Skeleton.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

__forceinline float squareRoot(float value) {
    return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(value)));
}

__forceinline bool orderedDifferent(float a, float b) {
    return a < b || a > b;
}

__forceinline void multiplyRow(float* row, __m128 rhsX, __m128 rhsY, __m128 rhsZ, __m128 rhsW) {
    const __m128 z = _mm_mul_ps(_mm_set1_ps(row[2]), rhsZ);
    const __m128 w = _mm_mul_ps(_mm_set1_ps(row[3]), rhsW);
    const __m128 y = _mm_mul_ps(_mm_set1_ps(row[1]), rhsY);
    const __m128 x = _mm_mul_ps(_mm_set1_ps(row[0]), rhsX);
    _mm_storeu_ps(row, _mm_add_ps(_mm_add_ps(w, z), _mm_add_ps(y, x)));
}

}  // namespace

void SetRotationFromBasis(Eva::EmVector* rotation, const Eva::EmMatrix* basis) {
    const auto& x = basis->Row(0);
    const auto& y = basis->Row(1);
    const auto& z = basis->Row(2);
    // Reuse scalar SSE diagonal values for the trace and maximum tests.
    const __m128 xxValue = _mm_load_ss(&x.x);
    const __m128 yyValue = _mm_load_ss(&y.y);
    const __m128 zzValue = _mm_load_ss(&z.z);
    const float xx = _mm_cvtss_f32(xxValue);
    const float yy = _mm_cvtss_f32(yyValue);
    const float zz = _mm_cvtss_f32(zzValue);
    const float xy = xx + yy;
    const float trace = xy + zz;
    if (trace >= 0.0f) {
        const float root = squareRoot(trace + 1.0f);
        const float factor = 0.5f / root;
        rotation->w = root * 0.5f;
        rotation->x = (y.z - z.y) * factor;
        rotation->y = (z.x - x.z) * factor;
        rotation->z = (x.y - y.x) * factor;
        return;
    }

    const __m128 maximum = _mm_max_ss(_mm_max_ss(xxValue, yyValue), zzValue);
    const float diagonal = _mm_cvtss_f32(maximum);
    if (!orderedDifferent(diagonal, xx)) {
        const float root = squareRoot((xx - (zz + yy)) + 1.0f);
        const float factor = 0.5f / root;
        rotation->x = root * 0.5f;
        rotation->y = (y.x + x.y) * factor;
        rotation->z = (z.x + x.z) * factor;
        rotation->w = (y.z - z.y) * factor;
    } else if (!orderedDifferent(diagonal, yy)) {
        const float root = squareRoot((yy - (zz + xx)) + 1.0f);
        const float factor = 0.5f / root;
        rotation->y = root * 0.5f;
        rotation->z = (y.z + z.y) * factor;
        rotation->x = (y.x + x.y) * factor;
        rotation->w = (z.x - x.z) * factor;
    } else {
        const float root = squareRoot((zz - xy) + 1.0f);
        const float factor = 0.5f / root;
        rotation->z = root * 0.5f;
        rotation->x = (z.x + x.z) * factor;
        rotation->y = (y.z + z.y) * factor;
        rotation->w = (x.y - y.x) * factor;
    }
}

void SetTransformFromMatrix(Eva::Transform* transform, const Eva::EmMatrix* matrix) {
    Eva::EmMatrix basis;
    const float z = NormalizeFpfAxis<false>(basis.Row(2), matrix->m[2]);
    const float y = NormalizeFpfAxis<false>(basis.Row(1), matrix->m[1]);
    const float x = NormalizeFpfAxis<false>(basis.Row(0), matrix->m[0]);
    transform->scale.Set(x, y, z, 1.0f);
    SetRotationFromBasis(&transform->rotate, &basis);
    transform->translate.v = _mm_loadu_ps(matrix->m[3]);
}

Eva::EmMatrix* PostMultiplyMatrix(Eva::EmMatrix* matrix, const Eva::EmMatrix* rhs) {
    const __m128 rhsZ = _mm_loadu_ps(rhs->m[2]);
    const __m128 rhsW = _mm_loadu_ps(rhs->m[3]);
    const __m128 rhsY = _mm_loadu_ps(rhs->m[1]);
    const __m128 rhsX = _mm_loadu_ps(rhs->m[0]);
    multiplyRow(matrix->m[0], rhsX, rhsY, rhsZ, rhsW);
    multiplyRow(matrix->m[1], rhsX, rhsY, rhsZ, rhsW);
    multiplyRow(matrix->m[2], rhsX, rhsY, rhsZ, rhsW);
    multiplyRow(matrix->m[3], rhsX, rhsY, rhsZ, rhsW);
    return matrix;
}

// The retail UCOMISS branches consider unordered lanes equal.
#ifdef _MSC_VER
#pragma float_control(precise, off, push)
#endif
int VectorsDiffer(const Eva::EmVector* a, const Eva::EmVector* b) {
#ifdef _MSC_VER
    if (a->x != b->x || a->y != b->y || a->z != b->z || a->w != b->w)
#else
    if (orderedDifferent(b->x, a->x) || orderedDifferent(b->y, a->y) ||
        orderedDifferent(b->z, a->z) || orderedDifferent(b->w, a->w))
#endif
        return 1;
    return 0;
}
#ifdef _MSC_VER
#pragma float_control(pop)
#endif

}  // namespace Battle
}  // namespace Game
}  // namespace XG
