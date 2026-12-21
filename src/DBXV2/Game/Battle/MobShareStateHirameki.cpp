#include "Game/Battle/MobShareStateHirameki.h"

#include <cstdint>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
int MobCheckTransformReset(Mob* mob, float value);  // 0x1400d00c0
int IsMobRemote(Mob* mob);                          // 0x1400d02d0
void MobRevertTransform(Mob* mob);                  // 0x1400d0ed0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x14012eb00
void MobShareStateHirameki::OnEnter() {
    MobStateShareBase::OnEnter();
    if (!IsRemoteControlled(m_mob08)) {
        if (MobCheckTransformReset(m_mob08, -1.0f) != 0) {
            MobRevertTransform(m_mob08);
        }
    }
}

// 0x14012eb60
// When the action ends, the skill at Mob+0x22e0 is entered as if it had been input.
int MobShareStateHirameki::OnUpdate(float) {
    if (IsRemoteControlled(m_mob08)) {
        return 0;
    }
    if (GetMobAction()->IsCurrentAnimFinished() != 0) {
        Command* command = MobField<Command*>(m_mob08, 0x4e8);
        command->ResetBcmState();
        command->ClearInputRing();
        command->SetSkillSlotEnabled(MobField<int>(m_mob08, 0x22e0), 1);
        command->ForceBcmEntry(1, MobField<int>(m_mob08, 0x22e0));
        MobField<unsigned int>(m_mob08, 0x64) |= 0x40;
        return MOB_STATE_SKILL;
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
