#include "Eva/CameraAnimator.h"
#include "Eva/Animation.h"
#include "Eva/EmCamera.h"

namespace XG {
namespace Eva {
namespace {
struct CameraAnimationValue {
    EmVector position;
    EmVector interest;
    float roll;
    float fov_y;
};
}

int CameraAnimator::Visit(EmCamera* camera) {
    if (!m_animation || m_animation->m_type != 1)
        return 0;

    const auto* flags = m_animation->m_node_flags;
    const auto* value = static_cast<const CameraAnimationValue*>(m_animation->m_data);
    if (*flags & 1) camera->SetPosition(value->position);
    if (*flags & 2) camera->SetInterest(value->interest);
    if (*flags & 4) {
        camera->SetRoll(value->roll);
        camera->SetFovY(value->fov_y);
    }
    return 0;
}

}  // namespace Eva
}  // namespace XG
