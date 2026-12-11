#include "Game/Battle/NeGbbItemStateNotice.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Item state handler at battle system +0xf150.
struct GbbItemNoticeHandler {
    void Notice(const GbbItemStateNoticeData* data);  // sub_140198d70
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbItemNoticeBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xf150];
    GbbItemNoticeHandler m_item_statef150;  // +0xf150
};
extern GbbItemNoticeBattleSystem* g_1415681c0;

// The packet of NeGbbSelectableSkillChange (vtable dat_140f8f7b8, payload
// size 0x18). Its constructor 0x140216f00 and destructor 0x140216f60 belong
// to that class; Request below wraps its 20-byte type 0x71 payload in it.
struct GbbSelectableSkillChangeData;
class CPacketGbbSelectableSkillChange : public NetPacketBase {
public:
    explicit CPacketGbbSelectableSkillChange(const GbbSelectableSkillChangeData* data);
    ~CPacketGbbSelectableSkillChange() override;
    int vf01() override;
};

NeGbbItemStateNotice::NeGbbItemStateNotice() {
    vf01();
}

int NeGbbItemStateNotice::GetPacketType() {
    return 0x71;
}

// Forwards a received notice to the battle system.
int NeGbbItemStateNotice::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbItemStateNoticeData* data = static_cast<const GbbItemStateNoticeData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbItemNoticeBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_item_statef150.Notice(data);
    return 1;
}

// Host only: sends the notice to every session slot, applying it locally
// for its own slot.
void NeGbbItemStateNotice::Request(short slot, int value0a, int value0c, short value0e,
                                   short value10) {
    GbbItemNoticeBattleSystem* system = g_1415681c0;
    if (system == nullptr || !system->IsGbb()) {
        return;
    }
    if (g_14157f0b0->m_host54 == 0) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    GbbItemStateNoticeData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 0x71;
    data.m_head.m_session02 = static_cast<char>(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_slot08 = slot;
    data.m_value0a = static_cast<short>(value0a);
    data.m_value0c = static_cast<short>(value0c);
    data.m_value0e = value0e;
    data.m_value10 = value10;
    for (unsigned int target = 0; target < count; ++target) {
        // Retail wraps the payload in the SelectableSkillChange packet
        // (payload size 0x18, four bytes past this 20-byte payload).
        CPacketGbbSelectableSkillChange packet(reinterpret_cast<const GbbSelectableSkillChangeData*>(&data));
        if (session == target) {
            vf06(&packet);
        } else {
            g_14157f0b0->SendTo(&packet, target, 1);
        }
    }
}

CPacketGbbItemStateNotice* CPacketGbbItemStateNotice::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbItemStateNotice(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
