#include "Game/Battle/NeUltCombStandby.h"
#include <vector>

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
    int IsRunning();             // sub_14017ac00: past the standby
    void CancelStandby();        // sub_14017ac30
    void Start(int player);      // sub_14017ae10
    void SetValue(float value);  // sub_14017b4d0

    unsigned char m_unknown00[0xf4];
};

// GUESS: names. Battle system (dat_1415681c0).
struct UltCombBattleSystem {
    // Battle slots in the order their requests are looked at.
    std::vector<int> GetPlayerOrder();  // sub_140155060

    unsigned char m_unknown0000[0x4c80];
    UltCombController m_ult_comb4c80;  // +0x4c80
};
extern UltCombBattleSystem* g_1415681c0;

// GUESS: names. An object that can refuse every standby (dat_1415681e0).
struct UltCombBlocker {
    int IsBlocked();  // ICF 0x140043140
};
extern UltCombBlocker* g_1415681e0;

NeUltCombStandby::NeUltCombStandby() {
    vf01();
}

int NeUltCombStandby::GetPacketType() {
    return 0x19;
}

int NeUltCombStandby::vf07() {
    return 0x18;
}

// The host let a player start, or refused the own request.
int NeUltCombStandby::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const UltCombStandbyNtcData* data = static_cast<const UltCombStandbyNtcData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    signed char player = data->m_player08;
    UltCombController& controller = g_1415681c0->m_ult_comb4c80;
    if (player >= 0) {
        controller.Start(player);
    } else {
        controller.CancelStandby();
    }
    return 1;
}

// Host: keeps the sender's request when it is newer than the last one.
int NeUltCombStandby::vf05(NetPacketBase* packet) {
    const UltCombStandbyReqData* data = CPacketUltCombStandbyReq::GetBody(packet);
    UltCombStandbyReqData& request = m_requests48[data->m_head.m_session02];
    if (static_cast<unsigned int>(request.m_head.m_sequence04) >=
        static_cast<unsigned int>(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    request = *data;
    return 1;
}

// Drops the player's request.
void NeUltCombStandby::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    m_requests48[player->m_index44] = UltCombStandbyReqData();
}

// Host: lets the first waiting request through and refuses the rest. The cleared
// entry keeps its sequence number, so older requests of the slot stay rejected.
void NeUltCombStandby::vf04(Job::HandlePrefix* job) {
    NeNetworkManager* network = g_14157f0b0;
    UltCombBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return;
    }
    UltCombController& controller = system->m_ult_comb4c80;
    int refuse = controller.IsRunning();
    if (g_1415681e0->IsBlocked()) {
        refuse = 1;
    }
    std::vector<int> players = system->GetPlayerOrder();
    for (unsigned int i = 0; i < players.size(); ++i) {
        UltCombStandbyReqData& request = m_requests48[players.at(i)];
        if (request.m_head.m_session02 < 0) {
            continue;
        }
        UltCombStandbyNtcData data;
        data.Reset();
        data.m_head.SetSession(network->GetLocalPlayer());
        data.m_head.m_sequence04 = NextSequence();
        if (!refuse) {
            data.m_player08 = request.m_head.m_session02;
        }
        CPacketUltCombStandbyNtc packet(&data);
        if (data.m_player08 >= 0) {
            network->Send(&packet, 4, 1);
            controller.SetValue(request.m_value08);
        } else {
            network->SendTo(&packet, request.m_head.m_session02, 1);
        }
        int sequence = request.m_head.m_sequence04;
        request = UltCombStandbyReqData();
        request.m_head.m_sequence04 = sequence;
        refuse = 1;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
