#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateYorokeDamage : public MobStateShareBase {
public:
    explicit MobShareStateYorokeDamage(Mob* mob) : MobStateShareBase(mob, MOB_STATE_YOROKE_DAMAGE, -1) {}
    void OnEnter() override;                  // [1] 0x14013a3e0
    int OnUpdate(float dt) override;          // [3] 0x14012b160 (shared)

private:
    int SelectStaggerBacId();                 // 0x14013a430
};
static_assert(sizeof(MobShareStateYorokeDamage) == 0x28, "MobShareStateYorokeDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
