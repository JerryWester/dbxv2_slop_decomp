#include "Eva/LightAnimator.h"
#include "Eva/Animation.h"
#include "Eva/EmLight.h"

namespace XG {
namespace Eva {
namespace {
struct LightAnimationValue {
    EmVector position;
    EmVector interest;
    EmColor diffuse;
    float attenuation_start;
    float attenuation_end;
    float inner_cone_angle;
    float outer_cone_angle;
};
}

int LightAnimator::Visit(EmLight* light) {
    if (!m_animation || m_animation->m_type != 2)
        return 0;

    light->m_type = m_animation->m_param;
    const auto* flags = m_animation->m_node_flags;
    const auto* value = static_cast<const LightAnimationValue*>(m_animation->m_data);
    if (*flags & 1) {
        light->m_position = value->position;
        if (*flags & 2) light->m_direction = value->interest - value->position;
    }
    if (*flags & 4) light->m_diffuse = value->diffuse;
    if (*flags & 8) {
        light->SetAttenuationRange(value->attenuation_start, value->attenuation_end);
        light->SetConeAngle(value->inner_cone_angle, value->outer_cone_angle);
    }
    return 0;
}

}  // namespace Eva
}  // namespace XG
