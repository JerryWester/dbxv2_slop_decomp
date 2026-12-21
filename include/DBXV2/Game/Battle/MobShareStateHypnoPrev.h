#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

class MobShareStateHypnoPrev : public MobStateShareBase {
public:
    explicit MobShareStateHypnoPrev(Mob* mob) : MobStateShareBase(mob, MOB_STATE_HYPNO_PREV, -1) {
        Reset();
    }
    void OnEnter() override;                  // [1] 0x14012edc0
    void OnExit() override;                   // [2] 0x14012edb0
    int OnUpdate(float dt) override;          // [3] 0x14012ee20
    virtual void Reset();                     // [16] 0x140029c70

private:
    int m_tapState28;  // +0x28 1 while a face button is tapped, 2 once let go
    int m_pad2c;       // +0x2c
};
static_assert(sizeof(MobShareStateHypnoPrev) == 0x30, "MobShareStateHypnoPrev size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
