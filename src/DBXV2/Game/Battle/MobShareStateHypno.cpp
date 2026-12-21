#include "Game/Battle/MobShareStateHypno.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

struct HypnoListener {
    virtual void vf00(int index);
#define V(n) virtual void n(int index);
    V(vf01) V(vf02) V(vf03) V(vf04) V(vf05) V(vf06) V(vf07) V(vf08) V(vf09)
    V(vf10) V(vf11) V(vf12) V(vf13) V(vf14) V(vf15) V(vf16) V(vf17) V(vf18)
#undef V
    virtual void OnFighterHypnotized(int index);  // [19] (GUESS: name)
};
struct QuestManagerView {
    std::uint8_t m_unknown000[0xa08];
    HypnoListener* m_listenera08;  // +0xa08
};
struct HypnoTarget {
    std::uint8_t m_unknown000[0x2f8];
    unsigned int m_flags2f8;  // +0x2f8

    int HasFlags(unsigned int mask) const { return (m_flags2f8 & mask) == mask; }  // 0x14012ec90
};

extern "C" {
extern QuestManagerView* g_1415681b8;

void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
int IsMobRemote(Mob* mob);                // 0x1400d02d0
HypnoTarget* sub_1408147f0(Mob* mob);
}
inline int IsActionFinished(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8 && action->IsCurrentAnimFinished() != 0;
}

}  // namespace

// 0x14012ec10
void MobShareStateHypno::OnEnter() {
    MobStateShareBase::OnEnter();
    if (GetMobAction()->m_actionIdB8 != 0x123 && GetMobAction()->m_actionIdB8 != 0x124) {
        QuestManagerView* quest = g_1415681b8;
        if (quest != nullptr) {
            HypnoListener* listener = quest->m_listenera08;
            if (listener != nullptr) {
                listener->OnFighterHypnotized(m_mob08->GetIndex());
            }
        }
        MobPlayAction(m_mob08, 0x122);
    }
}

// 0x14012ecb0
// 0x122 start, 0x123 loop for 5 seconds or until released, 0x124 end.
int MobShareStateHypno::OnUpdate(float dt) {
    if (IsMobRemote(m_mob08) != 0) {
        return 0;
    }
    int next = CheckCancelTransition();
    if (next != 0) {
        return next;
    }
    if (IsActionFinished(GetMobAction(), 0x124)) {
        next = CheckMovementOrIdle(0, 0);
        if (next != 0) {
            return next;
        }
    }
    if (IsActionFinished(GetMobAction(), 0x122)) {
        MobPlayAction(m_mob08, 0x123);
    }
    m_stateTimer14 += dt;
    if (GetMobAction()->m_actionIdB8 == 0x123) {
        HypnoTarget* target = sub_1408147f0(m_mob08);
        if ((target != nullptr && (target->m_flags2f8 & 0x80000) != 0) || m_stateTimer14 > 5.0f) {
            MobPlayAction(m_mob08, 0x124);
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
