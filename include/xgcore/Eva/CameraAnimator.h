#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {
class Animation;
class EmCamera;

// Applies the first camera-animation sample; broader visitor API is unreviewed.
class XGCORE_API CameraAnimator {
public:
    explicit CameraAnimator(const Animation* animation);  // Declaration only.
    int Visit(EmCamera* camera);

private:
    const Animation* m_animation;  // 0x00
};

}  // namespace Eva
}  // namespace XG
