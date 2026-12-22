#pragma once
#include "Game/Common/ModelResourceBase.h"

namespace XG {
namespace Eva {
class Skeleton;
}  // namespace Eva

namespace Game {
namespace Common {

// The functors ModelResourceBase::GetFunctor answers.
typedef DynToon::DynToonLightApplyingMCbFunctor<14> ToonLightFunctor;
typedef SceneMaterialParameterApplyingMCbFunctor SubBufferFunctor;

// The resource of an attached model.
class AttachResource : public ModelResourceBase {
public:
    unsigned int GetFlags();                // 0x14029ae70
    const char* GetNodeName();              // 0x14029aeb0
    const void* GetPhysicsData();           // 0x14029aed0
    Eva::Skeleton* GetSkeleton();           // 0x14029aee0
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
