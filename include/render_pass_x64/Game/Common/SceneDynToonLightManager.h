#pragma once
#include "XG/Api.h"
#include "XG/Singleton.h"

namespace XG {
namespace DynToon {
class DynToonRUController;

// Only the slot render_pass calls by offset is named; the name is a GUESS.
class IDynToonLightSource {
public:
    virtual void vf00() = 0;
    virtual void vf01() = 0;
    virtual DynToonRUController* GetController() = 0;  // 0x10 GUESS
    virtual void vf03() = 0;
    virtual void vf04() = 0;
    virtual void vf05() = 0;
    virtual void vf06() = 0;
    virtual void vf07() = 0;
    virtual void vf08() = 0;
    virtual void vf09() = 0;
    virtual void vf10() = 0;
    virtual void vf11() = 0;
    virtual void vf12() = 0;
    virtual void vf13() = 0;
    virtual float GetIntensity() const = 0;  // 0x70 GUESS
};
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
