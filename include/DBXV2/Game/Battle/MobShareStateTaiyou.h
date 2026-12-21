#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateTaiyou : public MobStateShareBase {
public:
    explicit MobShareStateTaiyou(Mob* mob) : MobStateShareBase(mob, MOB_STATE_TAIYOU, -1) {}
    void OnEnter() override;                  // [1] 0x140137ae0
    int OnUpdate(float dt) override;          // [3] 0x14012b160
};
static_assert(sizeof(MobShareStateTaiyou) == 0x28, "MobShareStateTaiyou size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
