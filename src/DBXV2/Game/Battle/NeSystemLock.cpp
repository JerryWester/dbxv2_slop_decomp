#include "Game/Battle/NeSystemLock.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct NeBattlePlayer {
    int GetArea() const;  // sub_1400c95f0

    unsigned char m_unknown00[0x44];
    unsigned int m_index44;
};

// GUESS: names. Resolved lock request handed to the battle system.
struct SystemLockInfo {
    NeBattlePlayer* m_first00[2];
    NeBattlePlayer* m_second10[2];
    int m_value20[2];
    int m_value28[2];
    unsigned short m_value30;
};

// GUESS: names. The battle system's lock handler (+0x4d78).
struct SystemLockHandler {
    void Start(const SystemLockInfo* info);  // sub_14014fce0
};

// GUESS: names. Battle system (dat_1415681c0).
struct SystemLockBattleSystem {
    int IsLockAllowed(int first, int second);  // sub_140156210
    int IsGbb();                               // xv2p_ProtectIsGbbMode
    NeBattlePlayer* GetPlayer(char index) {
        if (static_cast<unsigned char>(index) >= 14) {
            return nullptr;
        }
        return m_players3a58[index];
    }

    unsigned char m_unknown0000[0x3a58];
    NeBattlePlayer* m_players3a58[14];  // +0x3a58
    unsigned char m_unknown3ac8[0x4d78 - 0x3ac8];
    SystemLockHandler m_handler4d78;  // +0x4d78
};
extern SystemLockBattleSystem* g_1415681c0;

NeSystemLock::NeSystemLock() {
    vf01();
}

void NeSystemLock::SwapRequests(int slot_a, int slot_b) {
    if (static_cast<unsigned int>(slot_a) < 14 && static_cast<unsigned int>(slot_b) < 14) {
        SystemLockData request = m_requests48[slot_a];
        m_requests48[slot_a] = m_requests48[slot_b];
        m_requests48[slot_b] = request;
    }
}

// Resolves the announced slots and starts the lock.
int NeSystemLock::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemLockData* data = static_cast<const SystemLockData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    SystemLockBattleSystem* system = g_1415681c0;
    SystemLockInfo info;
    std::memset(&info, 0, sizeof(info));
    for (int i = 0; i < 2; ++i) {
        if (data->m_first08[i] >= 0) {
            info.m_first00[i] = system->GetPlayer(data->m_first08[i]);
            info.m_value20[i] = data->m_value0c[i];
        }
        if (data->m_second0a[i] >= 0) {
            info.m_second10[i] = system->GetPlayer(data->m_second0a[i]);
            info.m_value28[i] = data->m_value10[i];
        }
    }
    info.m_value30 = data->m_value16;
    for (int i = 0; i < 2; ++i) {
        NeBattlePlayer* first = info.m_first00[i];
        if (first == nullptr) {
            continue;
        }
        NeBattlePlayer* second = info.m_second10[i];
        if (second == nullptr) {
            continue;
        }
        if (!system->IsLockAllowed(first->m_index44, second->m_index44)) {
            return 0;
        }
        if (system->IsGbb()) {
            if (first->GetArea() != data->m_area14) {
                return 0;
            }
            if (second->GetArea() != data->m_area14) {
                return 0;
            }
        }
    }
    system->m_handler4d78.Start(&info);
    return 1;
}

// Host: keeps the sender's request when it is newer than the last one.
int NeSystemLock::vf05(NetPacketBase* packet) {
    const SystemLockData* data = CPacketSystemLockReq::GetBody(packet);
    SystemLockData& request = m_requests48[data->m_head.m_session02];
    if (static_cast<unsigned int>(request.m_head.m_sequence04) >=
        static_cast<unsigned int>(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    request = *data;
    return 1;
}

// Drops the player's own request and removes the player from all others.
void NeSystemLock::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) {
        return;
    }
    m_requests48[player->m_index44] = SystemLockData();
    for (int i = 0; i < 14; ++i) {
        SystemLockData& request = m_requests48[i];
        if (request.m_head.m_session02 < 0) {
            continue;
        }
        int index = player->m_index44;
        for (int j = 0; j < 2; ++j) {
            if (index == request.m_first08[j]) {
                request.m_first08[j] = -1;
            }
            if (index == request.m_second0a[j]) {
                request.m_second0a[j] = -1;
            }
        }
    }
}

void NeSystemLock::vf01() {
    INetworkBroadcast::vf01();
    for (int i = 0; i < 14; ++i) {
        m_requests48[i] = SystemLockData();
    }
}

// Host: announces the pending requests. The cleared entry keeps its sequence
// number, so older requests of the slot stay rejected.
void NeSystemLock::vf04(Job::HandlePrefix* job) {
    NeNetworkManager* network = g_14157f0b0;
    for (int i = 0; i < 14; ++i) {
        SystemLockData& request = m_requests48[i];
        if (request.m_head.m_session02 < 0) {
            continue;
        }
        SystemLockData data(8);
        data.m_head.SetSession(network->GetLocalPlayer());
        data.m_head.m_sequence04 = NextSequence();
        for (int j = 0; j < 2; ++j) {
            data.m_first08[j] = request.m_first08[j];
            data.m_second0a[j] = request.m_second0a[j];
            data.m_value0c[j] = request.m_value0c[j];
            data.m_value10[j] = request.m_value10[j];
        }
        data.m_area14 = request.m_area14;
        data.m_value16 = request.m_value16;
        CPacketSystemLockNtc packet(&data);
        network->Send(&packet, 4, 1);
        int sequence = request.m_head.m_sequence04;
        request = SystemLockData();
        request.m_head.m_sequence04 = sequence;
    }
}

CPacketSystemLockNtc::CPacketSystemLockNtc(const SystemLockData* data)
    : NetPacketBase(data, sizeof(SystemLockData)) {
}

CPacketSystemLockReq::CPacketSystemLockReq(const SystemLockData* data)
    : NetPacketBase(data, sizeof(SystemLockData)) {
}

// Out of line: vf04 calls 0x14021b7a0. PARTIAL: the retail deleting
// destructors 0x14021b7c0 and 0x14021b810 inline them (see
// CPacketGbbBattleStats).
CPacketSystemLockNtc::~CPacketSystemLockNtc() {
}

CPacketSystemLockReq::~CPacketSystemLockReq() {
}

CPacketSystemLockNtc* CPacketSystemLockNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemLockNtc(data, size);
}

CPacketSystemLockReq* CPacketSystemLockReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemLockReq(data, size);
}

// Validates a received payload: the type bytes agree, both sides name at
// least one slot, and every slot is -1 or a battle slot.
int CPacketSystemLockNtc::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) {
        return 0;
    }
    int sub_type = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != sub_type) {
        return 0;
    }
    const SystemLockData* data = static_cast<const SystemLockData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_first08[0] < 0 && data->m_first08[1] < 0) {
        return 0;
    }
    if (data->m_second0a[0] < 0 && data->m_second0a[1] < 0) {
        return 0;
    }
    for (int i = 0; i < 2; ++i) {
        if (data->m_first08[i] < -1 || data->m_first08[i] >= 14) {
            return 0;
        }
        if (data->m_second0a[i] < -1 || data->m_second0a[i] >= 14) {
            return 0;
        }
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
