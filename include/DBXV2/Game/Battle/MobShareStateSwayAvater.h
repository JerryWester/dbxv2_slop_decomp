#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateSwayAvater : public MobStateShareBase {
public:
    explicit MobShareStateSwayAvater(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SWAY_AVATER, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401375a0
    int OnUpdate(float dt) override;          // [3] 0x1401376f0
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_guardBroken28;  // +0x28 the dodge used up the last stamina
    int m_value2c;
};
static_assert(sizeof(MobShareStateSwayAvater) == 0x30, "MobShareStateSwayAvater size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
