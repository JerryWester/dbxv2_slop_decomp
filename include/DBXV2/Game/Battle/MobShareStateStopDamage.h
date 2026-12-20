#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateStopDamage : public MobStateShareBase {
public:
    explicit MobShareStateStopDamage(Mob* mob)
        : MobStateShareBase(mob, MOB_STATE_STOP_DAMAGE, -1), m_stopTime28(0) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401369e0
    void OnExit() override;                   // [2] 0x1401368a0
    int OnUpdate(float dt) override;          // [3] 0x140136d00
    virtual void Reset();                     // [16] 0x140136e00

private:
    int m_stopTime28;          // +0x28 16.16 frames left (Mob+0x1df0 seconds)
    float m_savedAnimSpeed2c;  // +0x2c animation speed restored on exit
    int m_canMash30;           // +0x30 the hit allows mashing out
    float m_mash34;            // +0x34 mashing still needed (Mob+0x1df4)
    int m_attacker38;          // +0x38 index of the attacker, -1 if none
    int m_attackerVoice3c;     // +0x3c voice the attacker plays on release
};
static_assert(sizeof(MobShareStateStopDamage) == 0x40, "MobShareStateStopDamage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
