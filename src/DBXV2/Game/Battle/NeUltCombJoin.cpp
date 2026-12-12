#include "Game/Battle/NeUltCombJoin.h"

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
    void SetJoined(int players);                        // sub_14017af20
    void ReceiveJoin(int session, int join, float value);  // sub_14017b1e0
};

// GUESS: names. Battle system (dat_1415681c0).
struct UltCombBattleSystem {
    unsigned char m_unknown0000[0x4c80];
    UltCombController m_ult_comb4c80;  // +0x4c80
};
extern UltCombBattleSystem* g_1415681c0;

NeUltCombJoin::NeUltCombJoin() {
    vf01();
}

int NeUltCombJoin::GetPacketType() {
    return 0x1b;
}

int NeUltCombJoin::vf07() {
    return 0x1a;
}

// The host announced who joined.
int NeUltCombJoin::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const UltCombJoinNtcData* data = static_cast<const UltCombJoinNtcData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    g_1415681c0->m_ult_comb4c80.SetJoined(data->m_players08);
    return 1;
}

// Host: keeps the sender's answer when it is newer than the last one.
int NeUltCombJoin::vf05(NetPacketBase* packet) {
    const UltCombJoinReqData* data = CPacketUltCombJoinReq::GetBody(packet);
    UltCombJoinReqData& request = m_requests48[data->m_head.m_session02];
    if (static_cast<unsigned int>(request.m_head.m_sequence04) >=
        static_cast<unsigned int>(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    request = *data;
    g_1415681c0->m_ult_comb4c80.ReceiveJoin(data->m_head.m_session02, data->m_join08, data->m_value0c);
    return 1;
}

// Drops the player's answer.
void NeUltCombJoin::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    m_requests48[player->m_index44] = UltCombJoinReqData();
}

void NeUltCombJoin::vf01() {
    INetworkBroadcast::vf01();
    for (int i = 0; i < kPlayerCount; ++i) {
        m_requests48[i] = UltCombJoinReqData();
    }
    std::memset(&m_notice128, 0, sizeof(m_notice128));
}

void NeUltCombJoin::Notify(int players) {
    m_notice128.m_pending00 = 1;
    m_notice128.m_players04 = players;
}

// Host: sends the waiting announcement. The cleared answers keep their sequence
// numbers, so older requests stay rejected.
void NeUltCombJoin::vf04(Job::HandlePrefix* job) {
    if (m_notice128.m_pending00 == 0) {
        return;
    }
    NeNetworkManager* network = g_14157f0b0;
    UltCombJoinNtcData data;
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_players08 = m_notice128.m_players04;
    CPacketUltCombJoinNtc packet(&data);
    network->Send(&packet, 4, 1);
    for (int i = 0; i < kPlayerCount; ++i) {
        int sequence = m_requests48[i].m_head.m_sequence04;
        m_requests48[i] = UltCombJoinReqData();
        m_requests48[i].m_head.m_sequence04 = sequence;
    }
    std::memset(&m_notice128, 0, sizeof(m_notice128));
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
