#include "Game/Battle/NeUltCombStandbyResult.h"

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
    void SetStandbyResult(int result, int kind, float value);  // sub_14017ad10
    void ReceiveStandbyResult(int session);                    // sub_14017b1b0
};

// GUESS: names. Battle system (dat_1415681c0).
struct UltCombBattleSystem {
    unsigned char m_unknown0000[0x4c80];
    UltCombController m_ult_comb4c80;  // +0x4c80
};
extern UltCombBattleSystem* g_1415681c0;

NeUltCombStandbyResult::NeUltCombStandbyResult() {
    vf01();
}

int NeUltCombStandbyResult::GetPacketType() {
    return 0x1d;
}

int NeUltCombStandbyResult::vf07() {
    return 0x1c;
}

// The host announced how the standby ended.
int NeUltCombStandbyResult::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const UltCombStandbyResultNtcData* data =
            static_cast<const UltCombStandbyResultNtcData*>(packet->GetData());
        if (data != nullptr) {
            g_1415681c0->m_ult_comb4c80.SetStandbyResult(data->m_result08, data->m_kind0b, data->m_value0c);
            return 1;
        }
    }
    return 0;
}

// Host: keeps the sender's report when it is newer than the last one.
int NeUltCombStandbyResult::vf05(NetPacketBase* packet) {
    const UltCombStandbyResultReqData* data = CPacketUltCombStandbyResultReq::GetBody(packet);
    UltCombStandbyResultReqData& request = m_requests48[data->m_head.m_session02];
    if (static_cast<unsigned int>(request.m_head.m_sequence04) >=
        static_cast<unsigned int>(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    UltCombController& controller = g_1415681c0->m_ult_comb4c80;
    request = *data;
    controller.ReceiveStandbyResult(data->m_head.m_session02);
    return 1;
}

// Drops the player's report.
void NeUltCombStandbyResult::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    m_requests48[player->m_index44] = UltCombStandbyResultReqData();
}

void NeUltCombStandbyResult::Notify(int result, int kind, float value) {
    m_pendingb8 = 1;
    m_resultbc = result;
    m_kindc0 = kind;
    m_valuec4 = value;
}

// Host: sends the waiting announcement. The cleared reports keep their sequence
// numbers, so older ones stay rejected.
void NeUltCombStandbyResult::vf04(Job::HandlePrefix* job) {
    if (m_pendingb8 == 0) {
        return;
    }
    NeNetworkManager* network = g_14157f0b0;
    if (g_1415681c0 == nullptr) {
        return;
    }
    UltCombStandbyResultNtcData data;
    data.Reset();
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_result08 = m_resultbc;
    data.m_kind0b = m_kindc0;
    data.m_value0c = m_valuec4;
    CPacketUltCombStandbyResultNtc packet(&data);
    network->Send(&packet, 4, 1);
    for (int i = 0; i < kPlayerCount; ++i) {
        int sequence = m_requests48[i].m_head.m_sequence04;
        m_requests48[i] = UltCombStandbyResultReqData();
        m_requests48[i].m_head.m_sequence04 = sequence;
    }
    m_pendingb8 = 0;
    m_resultbc = 0;
    m_kindc0 = 0;
    m_valuec4 = 0.0f;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
