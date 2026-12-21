#include "Game/Battle/MobShareStateWaitSsp.h"

#include <cstdint>

#include "Game/Battle/Mob.h"
#include "Game/Battle/MobAction.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

// Lives inside the battle manager, at +0x4b40.
struct SspDirector {
    int GetPhase();  // 0x1400b9190
};

extern "C" {
extern std::uint8_t* g_1415681c0;  // 0x1415681c0

void MobPlayAction(Mob* mob, int bacId);    // 0x1400c3be0
int MobEndSsp(Mob* mob, int bacId);         // 0x1400d53c0 next skill action = bacId + 2
int MobStartSspSkill(Mob* mob, int bacId);  // 0x1400d53f0 next skill action = bacId
int MobFailSsp(Mob* mob, int bacId);        // 0x1400d5400 next skill action = bacId + 3
int GetSspLoopAction(int bacId);            // 0x140120060 bacId + 1
}

template <class T>
inline T& MobField(Mob* mob, int offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<std::uint8_t*>(mob) + offset);
}
inline bool IsPlaying(MobAction* action, int bacId) {
    return bacId == action->m_actionIdB8;
}

}  // namespace

// 0x140139ad0
void MobShareStateWaitSsp::OnEnter() {
    MobStateShareBase::OnEnter();
    // Everyone but the caster just idles, on the ground (0) or in the air (1).
    int bacId = (MobField<std::uint8_t>(m_mob08, 0x54) & 0x30) != 0;
    m_isCaster28 = 0;
    if ((MobField<unsigned int>(m_mob08, 0x54) & 0x4000000) != 0) {
        m_isCaster28 = 1;
        bacId = MobField<int>(m_mob08, 0x22dc);
    }
    m_bacId2c = MobField<int>(m_mob08, 0x22dc);
    MobPlayAction(m_mob08, bacId);
}

// 0x140139b30
int MobShareStateWaitSsp::OnUpdate(float dt) {
    if (m_isCaster28 != 0) {
        switch (reinterpret_cast<SspDirector*>(g_1415681c0 + 0x4b40)->GetPhase()) {
        case 6:
            return MobStartSspSkill(m_mob08, m_bacId2c);
        case 5:
            return MobFailSsp(m_mob08, m_bacId2c);
        case 4:
            if (IsPlaying(GetMobAction(), m_bacId2c)) {
                MobPlayAction(m_mob08, GetSspLoopAction(m_bacId2c));
            }
            break;
        case 2:
            return MobEndSsp(m_mob08, m_bacId2c);
        }
        if (m_stateTimer14 > 20.0f) {
            return MobEndSsp(m_mob08, m_bacId2c);
        }
    } else if (m_stateTimer14 > 10.0f) {
        return CheckMovementOrIdle(0, 0);
    }
    m_stateTimer14 += dt;
    return 0;
}

// 0x140139c30
void MobShareStateWaitSsp::Reset() {
    m_isCaster28 = 0;
    m_bacId2c = -1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
