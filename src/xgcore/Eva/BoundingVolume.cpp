#include "Eva/BoundingVolume.h"
#include "Eva/EmDrawUtil.h"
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
    midpoint.v = _mm_div_ps(_mm_add_ps(minimum.v, maximum.v), _mm_set1_ps(2.0f));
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
    EmDrawUtil::SetShader(&context, EMDU_VERTEX_PC);
    EmDrawUtil::SetVertexDeclaration(&context, EMDU_VERTEX_PC);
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

void TranslateMatrix(EmMatrix* dst, const EmMatrix* src, float x, float y, float z) {
    for (int row = 0; row < 4; ++row) {
        const float w = src->m[row][3];
        dst->m[row][0] = w * x + src->m[row][0];
        dst->m[row][1] = w * y + src->m[row][1];
        dst->m[row][2] = w * z + src->m[row][2];
        dst->m[row][3] = w;
    }
}

}  // namespace Eva
}  // namespace XG
