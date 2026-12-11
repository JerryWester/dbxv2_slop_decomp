#include "Game/Battle/NeGbbSelectableSkillChange.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table).
struct GbbSkillPlayer {
    int IsActive();  // sub_1400d0210
};

// GUESS: names. Selectable-skill handler at battle system +0xd5e0.
struct GbbSkillHandler {
    void Change(const GbbSelectableSkillChangeData* data);              // sub_1401a2eb0
    void ChangeSynced(const GbbSelectableSkillChangeSyncedData* data);  // sub_1401a3030
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbSkillBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0x3a58];
    GbbSkillPlayer* m_players3a58[14];  // +0x3a58
    unsigned char m_unknown3ac8[0xd5e0 - 0x3ac8];
    GbbSkillHandler m_skilld5e0;  // +0xd5e0
};
extern GbbSkillBattleSystem* g_1415681c0;

NeGbbSelectableSkillChange::NeGbbSelectableSkillChange() {
    vf01();
}

NeGbbSelectableSkillChangeSynced::NeGbbSelectableSkillChangeSynced() {
    vf01();
}

int NeGbbSelectableSkillChange::GetPacketType() {
    return 0x6d;
}

int NeGbbSelectableSkillChangeSynced::GetPacketType() {
    return 0x6e;
}

// Forwards a received change to the battle system.
int NeGbbSelectableSkillChange::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbSelectableSkillChangeData* data =
        static_cast<const GbbSelectableSkillChangeData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbSkillBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_skilld5e0.Change(data);
    return 1;
}

// Forwards a received synced change to the battle system.
int NeGbbSelectableSkillChangeSynced::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbSelectableSkillChangeSyncedData* data =
        static_cast<const GbbSelectableSkillChangeSyncedData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbSkillBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_skilld5e0.ChangeSynced(data);
    return 1;
}

// Sends the change for an active player slot to every other session slot.
void NeGbbSelectableSkillChange::Request(short slot, int value0a, int value0c, int value10,
                                         short value14, short value16) {
    GbbSkillBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    if (static_cast<unsigned short>(slot) >= 14) {
        return;
    }
    GbbSkillPlayer* player = system->m_players3a58[slot];
    if (player == nullptr || !player->IsActive()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    GbbSelectableSkillChangeData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 0x6d;
    data.m_head.m_session02 = static_cast<char>(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_slot08 = slot;
    data.m_value0a = static_cast<short>(value0a);
    data.m_value0c = static_cast<short>(value0c);
    data.m_value10 = value10;
    data.m_value14 = value14;
    data.m_value16 = value16;
    for (unsigned int target = 0; target < count; ++target) {
        if (session != target) {
            CPacketGbbSelectableSkillChange packet(&data);
            g_14157f0b0->SendTo(&packet, target, 1);
        }
    }
}

// Sends the synced change to the given slot.
void NeGbbSelectableSkillChangeSynced::Request(short slot, int value0a, int value0c) {
    GbbSkillBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    NeNetworkManager::GetPlayerCount();  // result unused
    GbbSelectableSkillChangeSyncedData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 0x6e;
    data.m_slot08 = -1;
    data.m_value0a = -1;
    data.m_value0c = 0;
    data.m_head.m_session02 = static_cast<char>(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_slot08 = slot;
    data.m_value0a = static_cast<short>(value0a);
    data.m_value0c = value0c;
    CPacketGbbSelectableSkillChangeSynced packet(&data);
    g_14157f0b0->SendTo(&packet, slot, 1);
}

CPacketGbbSelectableSkillChange::CPacketGbbSelectableSkillChange(const GbbSelectableSkillChangeData* data)
    : NetPacketBase(data, sizeof(GbbSelectableSkillChangeData)) {
}

CPacketGbbSelectableSkillChangeSynced::CPacketGbbSelectableSkillChangeSynced(
    const GbbSelectableSkillChangeSyncedData* data)
    : NetPacketBase(data, sizeof(GbbSelectableSkillChangeSyncedData)) {
}

// Out of line: the Requests (and NeGbbItemStateNotice) call these copies.
CPacketGbbSelectableSkillChange::~CPacketGbbSelectableSkillChange() {
}

CPacketGbbSelectableSkillChangeSynced::~CPacketGbbSelectableSkillChangeSynced() {
}

CPacketGbbSelectableSkillChange* CPacketGbbSelectableSkillChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbSelectableSkillChange(data, size);
}

CPacketGbbSelectableSkillChangeSynced* CPacketGbbSelectableSkillChangeSynced::Create(const void* data,
                                                                                     int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbSelectableSkillChangeSynced(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
