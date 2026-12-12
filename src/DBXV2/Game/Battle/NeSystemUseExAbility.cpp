#include "Game/Battle/NeSystemUseExAbility.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

// Ability handler of the battle system (see Mob.cpp).
struct MobBattleObj4AB8 {
    void Func140067f30(int ability, int value, int flags, int extra0, int extra1, int extra2);
};
MobBattleObj4AB8* MobGetBattleObj4AB8();  // sub_140064940

NeSystemUseExAbility::NeSystemUseExAbility() {
    vf01();
}

// Applies an ability used by another player.
int NeSystemUseExAbility::vf05(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemUseExAbilityData* data = static_cast<const SystemUseExAbilityData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    MobBattleObj4AB8* abilities = MobGetBattleObj4AB8();
    if (abilities != nullptr) {
        abilities->Func140067f30(data->m_ability08, data->m_value0c, data->m_flags10, data->m_extra14,
                                  data->m_extra18, data->m_extra1c);
    }
    return 1;
}

void NeSystemUseExAbility::vf01() {
    INetworkBroadcast::vf01();
    std::vector<SystemUseExAbilityData> requests;
    m_requests48.swap(requests);
    std::vector<SystemUseAbilityResultEntry> results;
    m_results60.swap(results);
    SetUnknown38(1);
}

void NeSystemUseExAbility::Use(int ability, int value, int flags, int extra0, int extra1,
                               int extra2) {
    MonitorLock lock(m_monitor08);
    SystemUseExAbilityData data;
    data.m_ability08 = ability;
    data.m_value0c = value;
    data.m_flags10 = flags;
    data.m_extra14 = extra0;
    data.m_extra18 = extra1;
    data.m_extra1c = extra2;
    SystemUseExAbilityData entry = data;
    m_requests48.push_back(entry);
}

// Sends every queued request and result, then empties both queues.
void NeSystemUseExAbility::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_requests48.size(); ++i) {
        SystemUseExAbilityData request = m_requests48[i];
        SendRequest(request);
    }
    m_requests48.clear();
    for (unsigned int i = 0; i < m_results60.size(); ++i) {
        SystemUseAbilityResultEntry result = m_results60[i];
        SendResult(result);
    }
    m_results60.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
