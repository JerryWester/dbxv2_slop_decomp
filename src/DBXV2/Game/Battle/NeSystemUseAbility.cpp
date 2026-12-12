#include "Game/Battle/NeSystemUseAbility.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

// Ability handler of the battle system (see Mob.cpp).
struct MobBattleObj4AB8 {
    void Func140067f30(int ability, int value, int flags, int a, int b, int c);
};
MobBattleObj4AB8* MobGetBattleObj4AB8();  // sub_140064940

NeSystemUseAbility::NeSystemUseAbility() {
    vf01();
}

int NeSystemUseAbility::GetPacketType() {
    return 0x0f;
}

int NeSystemUseAbility::vf07() {
    return 0x0e;
}

// A result arrived; its handler is empty in the shipped game.
int NeSystemUseAbility::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemUseAbilityData* data = static_cast<const SystemUseAbilityData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    OnResult(data->m_ability08, data->m_value0c, data->m_head.m_session02, data->m_flags10);
    return 1;
}

// Applies an ability used by another player.
int NeSystemUseAbility::vf05(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemUseAbilityData* data = static_cast<const SystemUseAbilityData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    MobBattleObj4AB8* abilities = MobGetBattleObj4AB8();
    if (abilities != nullptr) {
        abilities->Func140067f30(data->m_ability08, data->m_value0c, data->m_flags10, 0, 0, 0);
    }
    return 1;
}

void NeSystemUseAbility::vf01() {
    INetworkBroadcast::vf01();
    std::vector<SystemUseAbilityData> requests;
    m_requests48.swap(requests);
    std::vector<SystemUseAbilityResultEntry> results;
    m_results60.swap(results);
    SetUnknown38(1);
}

void NeSystemUseAbility::Use(int ability, int value, int flags) {
    MonitorLock lock(m_monitor08);
    SystemUseAbilityData data;
    data.m_ability08 = ability;
    data.m_value0c = value;
    data.m_flags10 = flags;
    SystemUseAbilityData entry = data;
    m_requests48.push_back(entry);
}

// Sends every queued request and result, then empties both queues.
void NeSystemUseAbility::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_requests48.size(); ++i) {
        SystemUseAbilityData request = m_requests48[i];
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
