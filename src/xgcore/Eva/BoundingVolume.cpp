#include "Eva/BoundingVolume.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmParticleDraw.h"
#include "Eva/EmSpriteWork.h"

#include <cmath>
#include <cstring>

namespace XG {
namespace Eva {

BoundingVolume::ShapeType BoundingVolume::s_shape_type = BOX;
EmColor32 BoundingVolume::s_color_map[3] = {
    EmColor32(0xff00ff00), EmColor32(0xffffff00), EmColor32(0xffff0000),
};
const unsigned int BoundingVolume::k_sphere_segment = 8;

void BoundingVolume::SetBoundingShape(ShapeType shape) { s_shape_type = shape; }

void BoundingVolume::SetColor(ColorType type, unsigned int color) { s_color_map[type].value = color; }

EmColor32 BoundingVolume::GetColor(ColorType type) { return s_color_map[type]; }

BoundingVolume::BoundingVolume()
    : m_matrix(EmMathConst::mIdentity), m_color(s_color_map[NEUTRAL]) {
    std::memset(&m_sphere, 0, sizeof(m_sphere));
    std::memset(&m_min, 0, sizeof(m_min));
    std::memset(&m_max, 0, sizeof(m_max));
}

BoundingVolume::~BoundingVolume() = default;

void BoundingVolume::Compute(const EmVector& minimum, const EmVector& maximum) {
    std::memset(&m_sphere, 0, sizeof(m_sphere));
    std::memset(&m_min, 0, sizeof(m_min));
    std::memset(&m_max, 0, sizeof(m_max));
    m_min = minimum;
    m_max = maximum;

    EmVector midpoint;
    midpoint.v = _mm_div_ps(_mm_add_ps(_mm_load_ps(&minimum.x), _mm_load_ps(&maximum.x)), _mm_set1_ps(2.0f));
    const float x = maximum.x - midpoint.x;
    const float y = maximum.y - midpoint.y;
    const float z = maximum.z - midpoint.z;
    const float radius_squared = (x * x + y * y) + z * z;
    const float radius = sqrtf(radius_squared);
    m_min.w = radius_squared;
    m_sphere.w = radius;
    m_max.w = radius * 2.0f;
}

void BoundingVolume::Draw(EmDrawContext& context, int use_world, const EmMatrix& matrix, int status,
                          EmPriorityPass pass) {
    auto& shader = context.m_shader_context;
    const EmMatrix world = shader.m_world;
    m_matrix = EmMathConst::mIdentity;
    const EmVector center(m_sphere.x, m_sphere.y, m_sphere.z, 0.0f);
    if (use_world)
        m_matrix = world;
    EmMatrix local = matrix;
    m_matrix = *MultiplyMatrix(&local, &m_matrix);
    TranslateMatrix(&m_matrix, &m_matrix, center.x, center.y, center.z);

    m_color = s_color_map[status > 0 ? POSITIVE : (status < 0 ? NEGATIVE : NEUTRAL)];
    auto& device = context.m_ge_device_context;
    device.PushPriority();
    device.SetPriorityPass(pass);
    device.ApplyPriority();
    drawBounding(context);
    device.PopPriority();
    device.ApplyPriority();

    shader.m_matrix_dirty |= 3;
    shader.m_world = world;
}

__declspec(noinline) void BoundingVolume::drawBounding(EmDrawContext& context) {
    // EmDrawUtil::SetShader and SetVertexDeclaration for EMDU_VERTEX_PC, inlined here by LTCG.
    context.m_shader_context.ApplyFixProjXEnable();
    EmTechniqueContainer::GetInstance()->m_techniques[50]->ApplyTechnique(&context);
    ParticleDraw::applyVertexDeclaration(&context, 1);
    EmDrawUtil::ApplyMatrix(&context, 0, &m_matrix);
    switch (s_shape_type) {
    case SPHERE:
        EmDrawUtil::DrawSphereBase(&context, EmMathConst::vZero, m_sphere.w, m_color.value, 10);
        break;
    case BOX: {
        const EmVector size = m_max - m_min;
        EmDrawUtil::DrawBoxBase(&context, EmMathConst::vZero, size.x, size.y, size.z, m_color.value);
        break;
    }
    }
}

static inline void setMatrixElements(EmMatrix* dst,
                                     float m00, float m01, float m02, float m03,
                                     float m10, float m11, float m12, float m13,
                                     float m20, float m21, float m22, float m23,
                                     float m30, float m31, float m32, float m33) {
    dst->m[0][0] = m00;
    dst->m[0][1] = m01;
    dst->m[0][2] = m02;
    dst->m[0][3] = m03;
    dst->m[1][0] = m10;
    dst->m[1][1] = m11;
    dst->m[1][2] = m12;
    dst->m[1][3] = m13;
    dst->m[2][0] = m20;
    dst->m[2][1] = m21;
    dst->m[2][2] = m22;
    dst->m[2][3] = m23;
    dst->m[3][0] = m30;
    dst->m[3][1] = m31;
    dst->m[3][2] = m32;
    dst->m[3][3] = m33;
}

void TranslateMatrix(EmMatrix* dst, const EmMatrix* src, float x, float y, float z) {
    // Evaluate every source element before writing overlapping destination storage.
    setMatrixElements(dst,
        src->m[0][3] * x + src->m[0][0], src->m[0][3] * y + src->m[0][1], src->m[0][3] * z + src->m[0][2], src->m[0][3],
        src->m[1][3] * x + src->m[1][0], src->m[1][3] * y + src->m[1][1], src->m[1][3] * z + src->m[1][2], src->m[1][3],
        src->m[2][3] * x + src->m[2][0], src->m[2][3] * y + src->m[2][1], src->m[2][3] * z + src->m[2][2], src->m[2][3],
        src->m[3][3] * x + src->m[3][0], src->m[3][3] * y + src->m[3][1], src->m[3][3] * z + src->m[3][2], src->m[3][3]);
}

}  // namespace Eva
}  // namespace XG
