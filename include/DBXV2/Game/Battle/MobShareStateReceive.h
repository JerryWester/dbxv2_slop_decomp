#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateReceive : public MobStateShareBase {
public:
    explicit MobShareStateReceive(Mob* mob) : MobStateShareBase(mob, MOB_STATE_RECEIVE, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x1401316b0
    int OnUpdate(float dt) override;          // [3] 0x140131770
    virtual void Reset();                     // [16] 0x140131be0

private:
    int m_released28;       // +0x28 the blast is gone
    float m_freeTime2c;     // +0x2c seconds without contact
    float m_contactTime30;  // +0x30 seconds of new contact while letting go
    int m_pad34;            // +0x34
};
static_assert(sizeof(MobShareStateReceive) == 0x38, "MobShareStateReceive size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
