#include "Game/Battle/MobShareStateDodge.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const int kFirstDodgeBac = 0x1c2;
const unsigned int kDodgeBacCount = 3;

// Random number generator at Mob+0x90.
struct DodgeRandom {
    virtual void vf00();
    virtual void vf01();
    virtual void vf02();
    virtual unsigned int Next();  // +0x18
};

inline DodgeRandom* MobRandom(Mob* mob) {
    return reinterpret_cast<DodgeRandom*>(reinterpret_cast<std::uint8_t*>(mob) + 0x90);
}

extern "C" void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0

}  // namespace

// 0x140129050
void MobShareStateDodge::OnEnter() {
    MobStateShareBase::OnEnter();
    MobPlayAction(m_mob08, kFirstDodgeBac + MobRandom(m_mob08)->Next() % kDodgeBacCount);
}

// 0x1401290a0
int MobShareStateDodge::OnUpdate(float dt) {
    (void)dt;
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    int bacId = GetMobAction()->m_actionIdB8;
    if (bacId < kFirstDodgeBac || bacId > kFirstDodgeBac + 2 || GetMobAction()->IsCurrentAnimFinished() != 0) {
        return CheckMovementOrIdle(0, 0);
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
