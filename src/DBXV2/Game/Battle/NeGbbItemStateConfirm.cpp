#include "Game/Battle/NeGbbItemStateConfirm.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (MainSystem +0x3a58 table).
struct GbbItemPlayer {
    int IsActive();  // sub_1400d0210
};

// GUESS: names. Item state handler at battle system +0xf150.
struct GbbItemStateHandler {
    void Confirm(const GbbItemStateConfirmData* data);  // sub_140198c60
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbItemBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0x3a58];
    GbbItemPlayer* m_players3a58[14];  // +0x3a58
    unsigned char m_unknown3ac8[0xf150 - 0x3ac8];
    GbbItemStateHandler m_item_statef150;  // +0xf150
};
extern GbbItemBattleSystem* g_1415681c0;

// GUESS: name. sub_1401fd890 (result unused here).
int NetworkPrepareSend();

NeGbbItemStateConfirm::NeGbbItemStateConfirm() {
    vf01();
}

int NeGbbItemStateConfirm::GetPacketType() {
    return 0x70;
}

// Forwards a received confirmation to the battle system.
int NeGbbItemStateConfirm::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbItemStateConfirmData* data = static_cast<const GbbItemStateConfirmData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbItemBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_item_statef150.Confirm(data);
    return 1;
}

// Sends the confirmation for an active player slot; the host applies it
// locally through vf06 instead.
void NeGbbItemStateConfirm::Request(short slot, int value0a, int value0c, short value0e,
                                    short value10) {
    GbbItemBattleSystem* system = g_1415681c0;
    if (system == nullptr || !system->IsGbb()) {
        return;
    }
    if (static_cast<unsigned short>(slot) >= 14) {
        return;
    }
    GbbItemPlayer* player = system->m_players3a58[slot];
    if (player == nullptr || !player->IsActive()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    NetworkPrepareSend();
    GbbItemStateConfirmData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 0x70;
    data.m_head.m_session02 = static_cast<char>(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_slot08 = slot;
    data.m_value0a = static_cast<short>(value0a);
    data.m_value0c = static_cast<short>(value0c);
    data.m_value0e = value0e;
    data.m_value10 = value10;
    CPacketGbbItemStateConfirm packet(&data);
    if (g_14157f0b0->m_host54 != 0) {
        vf06(&packet);
    } else {
        g_14157f0b0->Send(&packet, 2, 1);
    }
}

CPacketGbbItemStateConfirm::CPacketGbbItemStateConfirm(const GbbItemStateConfirmData* data)
    : NetPacketBase(data, sizeof(GbbItemStateConfirmData)) {
}

// Out of line: Request calls 0x1402156d0 (see CPacketSystemCamera).
CPacketGbbItemStateConfirm::~CPacketGbbItemStateConfirm() {
}

CPacketGbbItemStateConfirm* CPacketGbbItemStateConfirm::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbItemStateConfirm(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
