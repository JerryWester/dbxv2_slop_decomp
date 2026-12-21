#include "Game/Battle/MobShareStatePlayerRaidHypnoRecovery.h"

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
void BattleCamPlay(void* cam, int kind, float time, int flag);         // 0x1400b9960
void MobPlayAction(Mob* mob, int bacId);                              // 0x1400c3be0
int IsMobPlayer(Mob* mob);                                            // 0x1400d0230
}

inline int IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}
inline void StopHypnoCamera(Mob* mob) {
    void* cam = g_14157f168;
    if (cam != nullptr && IsMobPlayer(mob) != 0) {
        BattleCamPlay(cam, 0x1b, -1.0f, 0);
    }
}

}  // namespace

// 0x140131480
void MobShareStatePlayerRaidHypnoRecovery::OnExit() {
    StopHypnoCamera(m_mob08);
}

// 0x1401314d0
void MobShareStatePlayerRaidHypnoRecovery::OnEnter() {
    MobStateShareBase::OnEnter();
    if (GetMobAction()->m_actionIdB8 != 0x30c) {
        MobPlayAction(m_mob08, 0x30c);
    }
}

// 0x140131510
int MobShareStatePlayerRaidHypnoRecovery::OnUpdate(float) {
    void* cam = g_14157f168;
    if (cam != nullptr && IsMobPlayer(m_mob08) != 0 && BattleCamIsPlaying(cam, 0x1b) == 0) {
        BattleCamPlay(cam, 0x1b, 1.0f, 0);
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        StopHypnoCamera(m_mob08);
        return next;
    }
    if (IsActionFinished(GetMobAction(), 0x30c)) {
        next = CheckMovementOrIdle(0, 0);
        if (next != 0) {
            MobShareStatePlayerRaidHypnoRecovery::OnExit();
            return next;
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
