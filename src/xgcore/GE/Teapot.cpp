#include "GE/Teapot.h"
#include <xmmintrin.h>

namespace XG {
namespace GE {

void EvaluatePatch(Float4* out, const Float4* points, float u, float v) {
    float iu = 1.0f - u;
    float iv = 1.0f - v;
    float iu2 = iu * iu;
    float iv2 = iv * iv;
    float u2 = u * u;
    float v2 = v * v;
    float row[4] = {iu2 * iu, 3.0f * u * iu2, 3.0f * iu * u2, u2 * u};
    float column[4] = {iv2 * iv, 3.0f * v * iv2, 3.0f * iv * v2, v2 * v};
    float weights[16];
    float* weight = weights;
    for (int i = 0; i < 4; ++i) {
        _mm_storeu_ps(weight, _mm_mul_ps(_mm_set1_ps(row[i]), _mm_loadu_ps(column)));
        weight += 4;
    }
    __m128 sum = _mm_setzero_ps();
    _mm_storeu_ps(&out->x, sum);
    weight = weights;
    for (int i = 0; i < 4; ++i) {
        for (int k = 0; k < 4; ++k) {
            sum = _mm_add_ps(sum, _mm_mul_ps(_mm_loadu_ps(&points->x), _mm_load1_ps(weight)));
            _mm_storeu_ps(&out->x, sum);
            ++points;
            ++weight;
        }
    }
}

void TeapotBuilder::Extract(TeapotArrays* out) {
    if (!m_mesh) return;
    int vertex_count = GetVertexCount();
    if (out->positions) {
        for (int i = 0; i < vertex_count; ++i) out->positions[i] = *m_mesh->m_positions_begin[i];
    }
    if (out->normals) {
        for (int i = 0; i < vertex_count; ++i) out->normals[i] = *m_mesh->m_normals_begin[i];
    }
    if (out->indices) {
        int index_count = GetIndexCount();
        for (int i = 0; i < index_count; ++i) out->indices[i] = m_mesh->m_indices_begin[i];
    }
}

}  // namespace GE
}  // namespace XG
