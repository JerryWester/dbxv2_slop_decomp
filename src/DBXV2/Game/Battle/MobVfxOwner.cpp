#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Mob.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Vfx/Manager.h"

int sub_14019b3e0(XG::Game::Vfx::Manager* manager);
int sub_1402798f0(XG::Game::Battle::Mob* mob);  // whether the fighter takes part in the battle
int sub_140279ad0();

namespace XG {
namespace Game {
namespace Battle {

// Mob writes itself behind the vtable.
static inline Mob* GetMob(const MobVfxOwner* owner) { return *reinterpret_cast<Mob* const*>(owner->m_pad08); }

void MobVfxOwner::Func121360() {
    Vfx::Manager* manager = Vfx::Manager::GetInstancePtr();
    if (manager != nullptr && sub_14019b3e0(manager)) manager->Func963A60(this);
}

void MobVfxOwner::vf10(Eva::EmVector& out) {
    if (GetMob(this) != nullptr) {
        out = GetMob(this)->GetDir();
    } else {
        out = Eva::EmMathConst::vY;
    }
}

// The frames that the effects of the fighter move on; none while time stands
// still for the fighter.
Vfx::EffectSfix32 MobVfxOwner::GetMotionStep() {
    Vfx::EffectSfix32 step;
    step.value = static_cast<int>(Common::GetFrameDelta() * (60.0f * 65536.0f));
    if (GetMob(this) != nullptr) {
        if (Core::MainSystem::GetInstancePtr()->Func156120(GetMob(this)) || (GetMob(this)->m_flags54 & 0x2000)) {
            step.value = 0;
        } else if (GetMob(this)->m_body4d8 != nullptr) {
            step.value = static_cast<int>(GetMob(this)->m_body4d8->vf85() * 65536.0f);
        }
    }
    return step;
}

void MobVfxOwner::vf11(Eva::EmVector& out) {
    if (GetMob(this) != nullptr) {
        out = GetMob(this)->GetUp();
    } else {
        out = Eva::EmMathConst::vY;
    }
}

int MobVfxOwner::IsVisible() {
    if (!sub_1402798f0(GetMob(this))) return 0;
    if (GetMob(this)->vf65() && sub_140279ad0()) return 0;
    if (!GetMob(this)->IsOnScreen()) return 0;
    if (GetMob(this)->m_flags74 & 0x1000) return 0;
    if (!GetMob(this)->vf44()) return 0;
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
