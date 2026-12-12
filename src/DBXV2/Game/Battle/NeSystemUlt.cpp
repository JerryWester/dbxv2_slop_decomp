#include "Game/Battle/NeSystemUlt.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct NeBattlePlayer {
    int Func1400cfb70();  // sub_1400cfb70: leaves the player out of an attack

    unsigned char m_unknown00[0x44];
    unsigned int m_index44;
};

// GUESS: names. State of the ultimate attacks.
struct SystemUltController {
    int IsTarget(int session, int player);                           // sub_140174480
    void Start(NeBattlePlayer* player, int value, int players);  // sub_140174650
};

// GUESS: names. Battle system (dat_1415681c0).
struct SystemUltBattleSystem {
    NeBattlePlayer* GetPlayer(unsigned int index) {
        return index < 14 ? m_players3a58[index] : nullptr;
    }

    unsigned char m_unknown0000[0x3a58];
    NeBattlePlayer* m_players3a58[14];  // +0x3a58
    unsigned char m_unknown3ac8[0x4b40 - 0x3ac8];
    SystemUltController m_ult4b40;  // +0x4b40
};
extern SystemUltBattleSystem* g_1415681c0;

NeSystemUlt::NeSystemUlt() {
    vf01();
}

int NeSystemUlt::GetPacketType() {
    return 0x0a;
}

int NeSystemUlt::vf07() {
    return 9;
}

// The host announced an attack.
int NeSystemUlt::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const SystemUltNtcData* data = static_cast<const SystemUltNtcData*>(packet->GetData());
        if (data != nullptr) {
            SystemUltBattleSystem* system = g_1415681c0;
            NeBattlePlayer* player = system->GetPlayer(data->m_player08);
            if (player != nullptr) {
                system->m_ult4b40.Start(player, data->m_unknown0a, data->m_players09);
            }
            return 1;
        }
    }
    return 0;
}

// Host: keeps the sender's request when it is newer than the last one, and
// finds the players it applies to.
int NeSystemUlt::vf05(NetPacketBase* packet) {
    const SystemUltReqData* data = CPacketSystemUltReq::GetBody(packet);
    Entry& entry = m_entries48[data->m_head.m_session02];
    if (static_cast<unsigned int>(entry.m_request00.m_head.m_sequence04) >=
        static_cast<unsigned int>(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    entry.m_request00 = *data;
    entry.m_players0c = 0;
    if ((data->m_flags08 & 1) != 0) {
        SystemUltBattleSystem* system = g_1415681c0;
        for (int i = 0; i < kPlayerCount; ++i) {
            NeBattlePlayer* player = system->GetPlayer(i);
            if (player != nullptr && player->Func1400cfb70()) {
                continue;
            }
            if (system->m_ult4b40.IsTarget(static_cast<const NetPacketHead*>(packet->m_data08)->m_session02, i)) {
                entry.m_players0c |= 1 << i;
            }
        }
    }
    return 1;
}

// Drops the player's request and takes the player out of the others.
void NeSystemUlt::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    Entry& entry = m_entries48[player->m_index44];
    entry.m_request00 = SystemUltReqData();
    entry.m_players0c = 0;
    for (int i = 0; i < kPlayerCount; ++i) {
        if (m_entries48[i].m_request00.m_head.m_session02 >= 0) {
            m_entries48[i].m_players0c &= ~(1 << player->m_index44);
        }
    }
}

void NeSystemUlt::vf01() {
    INetworkBroadcast::vf01();
    for (int i = 0; i < kPlayerCount; ++i) {
        m_entries48[i].m_request00 = SystemUltReqData();
        m_entries48[i].m_players0c = 0;
    }
}

// Host: announces the waiting requests. A cleared entry keeps its sequence
// number, so older requests of the slot stay rejected.
void NeSystemUlt::vf04(Job::HandlePrefix* job) {
    NeNetworkManager* network = g_14157f0b0;
    for (int i = 0; i < kPlayerCount; ++i) {
        Entry& entry = m_entries48[i];
        if (entry.m_request00.m_head.m_session02 < 0) {
            continue;
        }
        SystemUltNtcData data;
        data.m_head.SetSession(network->GetLocalPlayer());
        data.m_head.m_sequence04 = NextSequence();
        data.m_player08 = entry.m_request00.m_head.m_session02;
        data.m_players09 = entry.m_players0c;
        data.m_unknown0a = entry.m_request00.m_unknown0a;
        CPacketSystemUltNtc packet(&data);
        network->Send(&packet, 4, 1);
        int sequence = entry.m_request00.m_head.m_sequence04;
        entry.m_request00 = SystemUltReqData();
        entry.m_players0c = 0;
        entry.m_request00.m_head.m_sequence04 = sequence;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
