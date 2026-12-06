#pragma once
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "DynToon/DynToonLightSource.h"

namespace XG {
namespace DynToon {
class DynToonRUController;
}  // namespace DynToon

namespace Game {
namespace Common {

class RENDERPASS_API SceneDynToonLightManager : public Singleton<SceneDynToonLightManager> {
public:
    DynToon::IDynToonLightSource* GetLightSource(int id);
    int CreateAddLightSourceBasicFromDynTRUC(DynToon::DynToonRUController* controller);
    int CreateUnlitLightSource(DynToon::DynToonRUController* controller);
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
