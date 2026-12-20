#include "Game/Battle/MobShareStateRecovery.h"

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Rest actions, on the ground or in the air (GUESS: names).
enum RecoveryBac {
    BAC_REST_START = 0x44,
    BAC_REST_LOOP = 0x45,
    BAC_REST_END = 0x46,
    BAC_REST_START_AIR = 0x47,
    BAC_REST_LOOP_AIR = 0x48,
    BAC_REST_END_AIR = 0x49,
};

struct RecoveryRates {
    uint8_t m_pad00[0x38];
    float m_restTime38;  // +0x38 seconds of the rest loop (GUESS)
};
struct RecoveryRateHolder {
    const RecoveryRates* Get();  // sub_1402f5220
};

extern "C" {
extern RecoveryRateHolder* g_mob_rate_holder;  // 0x141568320

void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
int IsMobRemote(Mob* mob);                // 0x1400d02d0
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uint8_t*>(mob) + offset);
}
inline int IsRemoteControlled(Mob* mob) {
    return IsMobRemote(mob) != 0 && MobField<int>(mob, 0x273c) == 1;
}

}  // namespace

// 0x140131bf0
void MobShareStateRecovery::OnExit() {
    MobField<uint32_t>(m_mob08, 0x78) &= ~0x100u;
}

// 0x140131c00
void MobShareStateRecovery::OnEnter() {
    MobStateShareBase::OnEnter();
    m_restTime28 = 0;
    MobField<uint32_t>(m_mob08, 0x78) |= 0x100;
    m_restTime28 = static_cast<int>(g_mob_rate_holder->Get()->m_restTime38 * 65536.0f);
    MobPlayAction(m_mob08, (MobField<uint32_t>(m_mob08, 0x54) & 0x30) != 0 ? BAC_REST_START_AIR : BAC_REST_START);
}

// 0x140131c60
int MobShareStateRecovery::OnUpdate(float dt) {
    if (!IsRemoteControlled(m_mob08)) {
        int air = MobField<uint32_t>(m_mob08, 0x54) & 0x30;
        MobAction* action = GetMobAction();
        int end = air == 0 ? BAC_REST_END : BAC_REST_END_AIR;
        if (end == action->m_actionIdB8 && action->IsCurrentAnimFinished()) {
            return CheckMovementOrIdle(0, 0);
        }
        action = GetMobAction();
        int start = air == 0 ? BAC_REST_START : BAC_REST_START_AIR;
        int started = start == action->m_actionIdB8 && action->IsCurrentAnimFinished() ? 1 : 0;
        int loop = air == 0 ? BAC_REST_LOOP : BAC_REST_LOOP_AIR;
        if (started) {
            MobPlayAction(m_mob08, loop);
        } else if (loop == GetMobAction()->m_actionIdB8 &&
                   static_cast<int>(static_cast<int64_t>(m_stateTimer14 * 3932160.0f)) >= m_restTime28) {
            MobPlayAction(m_mob08, end);
        }
        if (start == GetMobAction()->m_actionIdB8 || loop == GetMobAction()->m_actionIdB8) {
            m_stateTimer14 += dt;
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
