#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI: MobShareStateRecovery : MobStateShareBase, state 0x25 (see the enum).
// The fighter rests to recover: start, a timed loop, then the end action.
class MobShareStateRecovery : public MobStateShareBase {
public:
    explicit MobShareStateRecovery(Mob* mob) : MobStateShareBase(mob, MOB_STATE_RECOVERY, -1), m_restTime28(0) {}
    void OnEnter() override;                  // [1] 0x140131c00
    void OnExit() override;                   // [2] 0x140131bf0
    int OnUpdate(float dt) override;          // [3] 0x140131c60

private:
    int m_restTime28;  // +0x28 length of the rest loop, 16.16 frames
};
static_assert(sizeof(MobShareStateRecovery) == 0x30, "MobShareStateRecovery size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
