// XG::Game::Common::CommonSceneShadow
#include "Game/Common/CommonSceneShadow.h"
#include <math.h>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Common {

using Eva::EmMathConst;
using Eva::EmVector;

CommonSceneShadow::CommonSceneShadow() {
    m_ortho_proj_scale = 1.0f;
    m_perspective = 1;
    m_lispsm = 0;
    m_moving_aabb = 0;
    m_unk240 = 0;
    m_unk2f0 = 0;
    m_unk2f4 = 0;
    m_shadow_far_param = 0;
    m_shadow_near = 0;
    m_shadow_far = 1000.0f;
    m_shadow_fade = 0;
    m_shadow_height = 0;
    m_shadow_height_offset = 0;
    m_scene_aabb_min.Set(100000.0f, 100000.0f, 100000.0f, 1.0f);
    m_scene_aabb_max.Set(-100000.0f, -100000.0f, -100000.0f, 1.0f);
    m_scene_aabb_enable = 0;
    m_force_scene_min_y = 0;
    m_scene_min_y = 0;
    m_unk28 = 1.0f;
    m_adjust_near_clip_coeff = 0;
    m_adjust_near_clip_threshold = 0.85f;
    m_unk34 = 0;
    m_unk350 = 0;
    m_unk354 = 0;
    m_aabb_floor_height = -9999.0f;
    m_aabb_ceiling_height = 9999.0f;
    m_frustum_center = EmMathConst::vZero;
    m_frustum_radius = 0;
    m_light_center = EmMathConst::vZero;
    for (int i = 0; i < 8; ++i) m_corners[i] = EmMathConst::vZero;
    for (int i = 0; i < 6; ++i) m_planes[i] = EmMathConst::vZero;
}

CommonSceneShadow::~CommonSceneShadow() {
    for (unsigned int i = 0; i < m_unk358.size(); ++i) std::vector<EmVector>().swap(m_unk358[i]);
    std::vector<std::vector<EmVector> >().swap(m_unk358);
    std::vector<EmVector>().swap(m_unk370);
}

int CommonSceneShadow::isAvailable() const { return m_scene_aabb_enable && m_lispsm ? 1 : 0; }

int CommonSceneShadow::isCullingShadow(const EmVector& position, const float& radius) const {
    EmVector d = m_light_center - position;
    float distance = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    int culled = distance > radius + m_frustum_radius;
    if (culled) return culled;
    for (unsigned int i = 0; i < 6; ++i) {
        const EmVector& plane = m_planes[i];
        if (!(position.x * plane.x + position.y * plane.y + position.z * plane.z + plane.w + radius > 0.0f)) {
            return 1;
        }
    }
    return culled;
}

void CommonSceneShadow::setShadowParameter(const ShadowParam& param) {
    setShadowFar(param.shadow_near, param.shadow_far, param.shadow_fade);
    setShadowHeight(param.shadow_height, param.shadow_height_offset);
    setPerspective(param.perspective);
    setLiSPSM(param.lispsm);
    setMovingAABB(param.moving_aabb);
    setOrthoProjScale(param.ortho_proj_scale);
    setAdjustNearClipCoeff(param.adjust_near_clip_coeff);
    setAdjustNearClipThreshold(param.adjust_near_clip_threshold);
    m_scene_min_y = param.scene_min_y;
    m_force_scene_min_y = param.force_scene_min_y;
    setSceneAABB(param.scene_aabb_enable, param.scene_aabb_min, param.scene_aabb_max);
    setAABBFloorHeight(param.aabb_floor_height);
    setAABBCeilingHeight(param.aabb_ceiling_height);
}

Eva::EmMatrix& mulMatrix(Eva::EmMatrix& lhs, const Eva::EmMatrix& rhs) {
    __m128 r0 = rhs.r[0];
    __m128 r1 = rhs.r[1];
    __m128 r2 = rhs.r[2];
    __m128 r3 = rhs.r[3];
    for (int i = 0; i < 4; ++i) {
        __m128 x = _mm_set1_ps(lhs.m[i][0]);
        __m128 y = _mm_set1_ps(lhs.m[i][1]);
        __m128 z = _mm_set1_ps(lhs.m[i][2]);
        __m128 w = _mm_set1_ps(lhs.m[i][3]);
        lhs.r[i] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(w, r3), _mm_mul_ps(z, r2)),
                              _mm_add_ps(_mm_mul_ps(y, r1), _mm_mul_ps(x, r0)));
    }
    return lhs;
}

Eva::EmVector& mulVectorMatrix(Eva::EmVector& v, const Eva::EmMatrix& m) {
    float x = v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + v.w * m.m[3][0];
    float y = v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + v.w * m.m[3][1];
    float z = v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + v.w * m.m[3][2];
    float w = v.x * m.m[0][3] + v.y * m.m[1][3] + v.z * m.m[2][3] + v.w * m.m[3][3];
    v.Set(x, y, z, w);
    return v;
}

void matrixLookAtLH(Eva::EmMatrix& out, const Eva::EmVector& eye, const Eva::EmVector& at, const Eva::EmVector& up) {
    Eva::EmVector zaxis = at - eye;
    float zlen = sqrtf(zaxis.x * zaxis.x + zaxis.y * zaxis.y + zaxis.z * zaxis.z);
    if (zlen != 0.0f) {
        float inv = 1.0f / zlen;
        zaxis.v = _mm_mul_ps(zaxis.v, _mm_set1_ps(inv));
    }
    Eva::EmVector xaxis;
    xaxis.Set(up.y * zaxis.z - up.z * zaxis.y,
              up.z * zaxis.x - up.x * zaxis.z,
              up.x * zaxis.y - up.y * zaxis.x,
              up.w);
    float xlen = sqrtf(xaxis.x * xaxis.x + xaxis.y * xaxis.y + xaxis.z * xaxis.z);
    if (xlen != 0.0f) {
        float inv = 1.0f / xlen;
        xaxis.v = _mm_mul_ps(xaxis.v, _mm_set1_ps(inv));
    }
    Eva::EmVector yaxis;
    yaxis.Set(zaxis.y * xaxis.z - zaxis.z * xaxis.y,
              zaxis.z * xaxis.x - zaxis.x * xaxis.z,
              zaxis.x * xaxis.y - zaxis.y * xaxis.x,
              zaxis.w);
    out.Row(0).Set(xaxis.x, yaxis.x, zaxis.x, 0.0f);
    out.Row(1).Set(xaxis.y, yaxis.y, zaxis.y, 0.0f);
    out.Row(2).Set(xaxis.z, yaxis.z, zaxis.z, 0.0f);
    out.Row(3).Set(-(eye.x * xaxis.x + eye.y * xaxis.y + eye.z * xaxis.z),
                   -(eye.x * yaxis.x + eye.y * yaxis.y + eye.z * yaxis.z),
                   -(eye.x * zaxis.x + eye.y * zaxis.y + eye.z * zaxis.z),
                   1.0f);
}

void matrixOrthoOffCenterLH(Eva::EmMatrix& out, float l, float r, float b, float t, float zn, float zf) {
    const Eva::EmMatrix& id = EmMathConst::mIdentity;
    out.Row(0) = id.Row(0);
    out.Row(1) = id.Row(1);
    out.Row(2) = id.Row(2);
    out.Row(3) = id.Row(3);
    out.m[0][0] = 2.0f / (r - l);
    out.m[1][1] = 2.0f / (t - b);
    out.m[2][2] = 1.0f / (zf - zn);
    out.m[3][0] = -(l + r) / (r - l);
    out.m[3][1] = -(b + t) / (t - b);
    out.m[3][2] = -zn / (zf - zn);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
