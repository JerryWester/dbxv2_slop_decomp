#include "Game/Battle/NeUltCombResult.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct NeBattlePlayer {
    unsigned char m_unknown00[0x44];
    unsigned int m_index44;
};

// GUESS: names. State of the running ultimate combination.
struct UltCombController {
    void SetResult(CPacketUltCombResultNtc* packet);                // sub_14017ac80
    void ReceiveResult(int session, int result, int player_result);  // sub_14017aff0
};

// GUESS: names. Battle system (dat_1415681c0).
struct UltCombBattleSystem {
    unsigned char m_unknown0000[0x4c80];
    UltCombController m_ult_comb4c80;  // +0x4c80
};
extern UltCombBattleSystem* g_1415681c0;

NeUltCombResult::NeUltCombResult() {
    vf01();
}

int NeUltCombResult::GetPacketType() {
    return 0x1f;
}

int NeUltCombResult::vf07() {
    return 0x1e;
}

int NeUltCombResult::vf12(int value) {
    return value == 2;
}

// The host announced the results.
int NeUltCombResult::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const UltCombResultNtcData* data = static_cast<const UltCombResultNtcData*>(packet->GetData());
        if (data != nullptr) {
            UltCombBattleSystem* system = g_1415681c0;
            CPacketUltCombResultNtc notice(data);
            system->m_ult_comb4c80.SetResult(&notice);
            return 1;
        }
    }
    return 0;
}

// Host: keeps the sender's result when it is newer than the last one.
int NeUltCombResult::vf05(NetPacketBase* packet) {
    const UltCombResultReqData* data = CPacketUltCombResultReq::GetBody(packet);
    UltCombResultReqData& request = m_requests48[data->m_head.m_session02];
    if (static_cast<unsigned int>(request.m_head.m_sequence04) >=
        static_cast<unsigned int>(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    request = *data;
    g_1415681c0->m_ult_comb4c80.ReceiveResult(data->m_head.m_session02, data->m_result08,
                                                data->m_unknown09);
    return 1;
}

// Drops the player's result.
void NeUltCombResult::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    m_requests48[player->m_index44] = UltCombResultReqData();
}

void NeUltCombResult::vf01() {
    INetworkBroadcast::vf01();
    for (int i = 0; i < kPlayerCount; ++i) {
        m_requests48[i] = UltCombResultReqData();
    }
    m_pendingf0 = 0;
    m_resultf4 = 0;
    std::memset(m_playersf8, 0, sizeof(m_playersf8));
}

void NeUltCombResult::Notify(int result, const unsigned char* players) {
    m_pendingf0 = 1;
    m_resultf4 = result;
    for (int i = 0; i < kPlayerCount; ++i) {
        m_playersf8[i] = players[i];
    }
}

// Host: sends the waiting announcement. The cleared results keep their sequence
// numbers, so older requests stay rejected.
void NeUltCombResult::vf04(Job::HandlePrefix* job) {
    if (m_pendingf0 == 0) {
        return;
    }
    NeNetworkManager* network = g_14157f0b0;
    UltCombResultNtcData data;
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_result08 = m_resultf4;
    for (int i = 0; i < kPlayerCount; ++i) {
        data.m_players09[i] = m_playersf8[i];
    }
    CPacketUltCombResultNtc packet(&data);
    network->Send(&packet, 4, 1);
    for (int i = 0; i < kPlayerCount; ++i) {
        int sequence = m_requests48[i].m_head.m_sequence04;
        m_requests48[i] = UltCombResultReqData();
        m_requests48[i].m_head.m_sequence04 = sequence;
    }
    m_pendingf0 = 0;
    m_resultf4 = 0;
    std::memset(m_playersf8, 0, sizeof(m_playersf8));
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
