#include "Game/Battle/NeGbbItemLayoutSync.h"
#include <algorithm>
#include <cstddef>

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

// Presets the payload twice: once member by member, then through the same head
// clear as GbbSelectableSkillSyncData plus an empty layout temporary.
// PARTIAL (45%): the layout temporary (frame, /GS cookie, slot copies) agrees
// with retail. There the first preset's head bytes +1..+7 stay stored before
// the second one, no 0xff is left at +0x09, and the second empty slot is built
// after the head clear instead of before it.
GbbItemLayoutSyncData::GbbItemLayoutSyncData() {
    m_head.m_unknown01 = 0;
    m_head.m_session02 = -1;
    m_head.m_unknown03 = 0;
    m_head.m_sequence04 = 0;

    m_head.m_type00 = 0x6f;
    m_head.m_unknown01 = 0;
    std::fill_n(reinterpret_cast<unsigned char*>(&m_head) + offsetof(NetPacketHead, m_unknown03),
                sizeof(NetPacketHead) - offsetof(NetPacketHead, m_unknown03), 0);
    m_layout08 = GbbItemLayout();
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
