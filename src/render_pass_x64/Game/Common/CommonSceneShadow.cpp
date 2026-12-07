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

}  // namespace Common
}  // namespace Game
}  // namespace XG
