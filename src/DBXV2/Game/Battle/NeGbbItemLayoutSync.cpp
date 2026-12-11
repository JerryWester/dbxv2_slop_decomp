#include "Game/Battle/NeGbbItemLayoutSync.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Item handler at battle system +0xf150.
struct GbbItemLayoutHandler {
    void SetLayout(const GbbItemLayoutSyncData* data);  // sub_140198bf0
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbItemLayoutBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xf150];
    GbbItemLayoutHandler m_itemf150;  // +0xf150
};
extern GbbItemLayoutBattleSystem* g_1415681c0;

// PARTIAL (0%): retail has a /GS cookie and an rbp frame. It first stores a
// partial preset (bytes 1..7 with session 0xff, byte 0x0d = 0xff and the
// dwords at 0x10..0x38 = 0xffff), then the type and zero bytes, then copies
// a 13-dword 0xffff temporary (built from an addressable int local) over the
// layout. A GbbItemLayout default constructor plus m_layout08 =
// GbbItemLayout() gives the temporary and the cookie but not the preset
// stores or frame; the element type behind the preset is unidentified.
GbbItemLayoutSyncData::GbbItemLayoutSyncData() {
    m_head.m_type00 = 0x6f;
    m_head.m_unknown01 = 0;
    m_head.m_session02 = -1;
    m_head.m_unknown03 = 0;
    m_head.m_sequence04 = 0;
    for (int i = 0; i < 13; ++i) {
        m_layout08.m_items[i] = 0xffff;
    }
}

NeGbbItemLayoutSync::NeGbbItemLayoutSync() {
    vf01();
}

int NeGbbItemLayoutSync::GetPacketType() {
    return 0x6f;
}

// Forwards a received layout to the battle system.
int NeGbbItemLayoutSync::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbItemLayoutSyncData* data = static_cast<const GbbItemLayoutSyncData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbItemLayoutBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_itemf150.SetLayout(data);
    return 1;
}

// Sends the layout to every other session slot.
void NeGbbItemLayoutSync::Request(const GbbItemLayout* layout) {
    GbbItemLayoutBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    GbbItemLayoutSyncData data;
    data.m_head.m_session02 = static_cast<char>(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_layout08 = *layout;
    CPacketGbbItemLayoutSync packet(&data);
    for (unsigned int target = 0; target < count; ++target) {
        if (target != session) {
            g_14157f0b0->SendTo(&packet, target, 1);
        }
    }
}

CPacketGbbItemLayoutSync::CPacketGbbItemLayoutSync(const GbbItemLayoutSyncData* data)
    : NetPacketBase(data, sizeof(GbbItemLayoutSyncData)) {
}

// Out of line: Request calls 0x1402152d0 (see CPacketGbbItemStateConfirm).
CPacketGbbItemLayoutSync::~CPacketGbbItemLayoutSync() {
}

CPacketGbbItemLayoutSync* CPacketGbbItemLayoutSync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbItemLayoutSync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
