#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateShootingFw : public MobStateShareBase {
public:
    explicit MobShareStateShootingFw(Mob* mob) : MobStateShareBase(mob, MOB_STATE_SHOOTING_FW, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401336c0
    int OnUpdate(float dt) override;          // [3] 0x140133910
    virtual void Reset();                     // [16] 0x140133fa0

private:
    int m_pendingEndBac28;      // +0x28 closing action being played, -1 if none
    unsigned int m_prevFlags68_2c;  // +0x2c Mob+0x68 when the state started
    int m_skipRise30;           // +0x30 ascend is still held from SuiteHeight: do not rise
    int m_prevIdleVariant34;    // +0x34
};
static_assert(sizeof(MobShareStateShootingFw) == 0x38, "MobShareStateShootingFw size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
