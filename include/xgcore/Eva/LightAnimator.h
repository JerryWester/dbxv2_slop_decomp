#pragma once
#include "XG/Api.h"

namespace XG {
namespace Eva {
class Animation;
class EmLight;

// Applies the first light-animation sample; broader visitor API is unreviewed.
class XGCORE_API LightAnimator {
public:
    explicit LightAnimator(const Animation* animation);  // Declaration only.
    int Visit(EmLight* light);

private:
    const Animation* m_animation;  // 0x00
};

}  // namespace Eva
}  // namespace XG
