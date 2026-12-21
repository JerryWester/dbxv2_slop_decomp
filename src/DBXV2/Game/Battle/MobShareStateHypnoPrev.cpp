#include "Game/Battle/MobShareStateHypnoPrev.h"

#include <cstdint>

#include "Game/Battle/Command.h"
#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
extern void* g_14157f958;

void MobPlayAction(Mob* mob, int bacId);  // 0x1400c3be0
void sub_1407fa940(void* manager, int id);
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}

}  // namespace

// 0x14012edb0
void MobShareStateHypnoPrev::OnExit() {
    MobField<unsigned int>(m_mob08, 0x78) &= ~0x20u;
}

// 0x14012edc0
void MobShareStateHypnoPrev::OnEnter() {
    MobStateShareBase::OnEnter();
    MobField<unsigned int>(m_mob08, 0x78) |= 0x20;
    int bacId = GetMobAction()->m_actionIdB8;
    if (bacId < 0x11d || bacId > 0x121) {
        MobPlayAction(m_mob08, 0x11d);
    }
    sub_1407fa940(g_14157f958, MobField<int>(m_mob08, 0x2300));
}

// 0x14012ee20
// Steps through the actions 0x11d..0x121; tapping a face button skips one step.
int MobShareStateHypnoPrev::OnUpdate(float) {
    int next = m_mob08->vf62() != 0 ? CheckMovementOrIdle(0, 0) : CheckCancelTransition();
    if (next == 0) {
        MobAction* action = GetMobAction();
        int bacId = action->m_actionIdB8;
        int nextBac = bacId + 1;
        int finished = action->IsCurrentAnimFinished() != 0;
        switch (bacId) {
        default:
            if (finished) {
                next = MOB_STATE_HYPNO;
            }
            break;
        case 0x11d:
        case 0x11e:
        case 0x11f: {
            Command* command = MobField<Command*>(m_mob08, 0x4e8);
            if (command != nullptr) {
                if (m_tapState28 == 0 && command->IsAnyFaceButtonTappedRecently() != 0) {
                    m_tapState28 = 1;
                }
                if (m_tapState28 == 1 && command->IsAnyFaceButtonTappedRecently() == 0) {
                    m_tapState28 = 2;
                }
            }
            if (finished) {
                if (m_tapState28 != 1) {
                    bacId = nextBac;
                }
                m_tapState28 = 0;
                nextBac = bacId + 1;
            }
        }
        // fall through
        case 0x120:
            if (finished) {
                MobPlayAction(m_mob08, nextBac);
            }
            break;
        }
    }
    return next;
}

// Folds with 0x140029c70.
void MobShareStateHypnoPrev::Reset() {
    m_tapState28 = 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
