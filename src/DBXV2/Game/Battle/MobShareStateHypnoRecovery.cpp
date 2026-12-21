#include "Game/Battle/MobShareStateHypnoRecovery.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
extern void* g_14157f168;  // camera manager

int BattleCamIsPlaying(void* cam, int kind);                          // 0x1400b9380
void BattleCamWatch(void* cam, int mobIndex);                         // 0x1400b9580
void BattleCamStopWatch(void* cam);                                   // 0x1400b8c60
void BattleCamPlay(void* cam, int kind, float time, int flag);         // 0x1400b9960
void MobPlayAction(Mob* mob, int bacId);                              // 0x1400c3be0
int IsMobPlayer(Mob* mob);                                            // 0x1400d0230
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline int IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}
inline void StopHypnoCamera(Mob* mob) {
    void* cam = g_14157f168;
    if (cam != nullptr) {
        if (IsMobPlayer(mob) != 0) {
            BattleCamPlay(cam, 0x1b, -1.0f, 0);
        } else {
            BattleCamStopWatch(cam);
        }
    }
}

}  // namespace

// 0x14012ef40
void MobShareStateHypnoRecovery::OnExit() {
    StopHypnoCamera(m_mob08);
}

// 0x14012ef90
void MobShareStateHypnoRecovery::OnEnter() {
    MobStateShareBase::OnEnter();
    if (GetMobAction()->m_actionIdB8 != 0x11c) {
        MobPlayAction(m_mob08, 0x11c);
    }
}

// 0x14012efd0
int MobShareStateHypnoRecovery::OnUpdate(float) {
    void* cam = g_14157f168;
    if (cam != nullptr) {
        if (IsMobPlayer(m_mob08) != 0) {
            if (BattleCamIsPlaying(cam, 0x1b) == 0) {
                BattleCamPlay(cam, 0x1b, 1.0f, 0);
            }
        } else {
            // The player who caused it watches the victim.
            Mob* attacker = MobField<Mob*>(m_mob08, 0x1e20);
            if (attacker != nullptr && IsMobPlayer(attacker) != 0 && BattleCamIsPlaying(cam, 0x1a) == 0) {
                BattleCamWatch(cam, m_mob08->GetIndex());
            }
        }
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        StopHypnoCamera(m_mob08);
        return next;
    }
    if (IsActionFinished(GetMobAction(), 0x11c)) {
        next = CheckMovementOrIdle(0, 0);
        if (next != 0) {
            MobShareStateHypnoRecovery::OnExit();
            return next;
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
