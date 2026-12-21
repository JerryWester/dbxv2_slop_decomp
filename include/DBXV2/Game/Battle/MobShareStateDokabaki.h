#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateDokabaki : public MobStateShareBase {
public:
    explicit MobShareStateDokabaki(Mob* mob) : MobStateShareBase(mob, MOB_STATE_DOKABAKI, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x140129110
    void OnExit() override;                   // [2] 0x140129100
    int OnUpdate(float dt) override;          // [3] 0x140129320
    virtual void Reset();                     // [16] 0x140124ee0

private:
    int m_started28;   // +0x28
    int m_opponent2c;  // +0x2c fighter index from Mob+0x2714
};
static_assert(sizeof(MobShareStateDokabaki) == 0x30, "MobShareStateDokabaki size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
