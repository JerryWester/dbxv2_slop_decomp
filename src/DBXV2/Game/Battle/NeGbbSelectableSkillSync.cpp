#include "Game/Battle/NeGbbSelectableSkillSync.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Selectable-skill handler at battle system +0xd5e0.
struct GbbSkillSyncHandler {
    void Sync(const GbbSelectableSkillSyncData* data);  // sub_1401a3020
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbSkillSyncBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xd5e0];
    GbbSkillSyncHandler m_skilld5e0;  // +0xd5e0
};
extern GbbSkillSyncBattleSystem* g_1415681c0;

NeGbbSelectableSkillSync::NeGbbSelectableSkillSync() {
    vf01();
}

int NeGbbSelectableSkillSync::GetPacketType() {
    return 0x6c;
}

// Forwards a received skill set to the battle system.
int NeGbbSelectableSkillSync::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbSelectableSkillSyncData* data =
        static_cast<const GbbSelectableSkillSyncData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbSkillSyncBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_skilld5e0.Sync(data);
    return 1;
}

// Sends the skill set to every other session slot.
void NeGbbSelectableSkillSync::Request(const GbbSelectableSkillSet* skills) {
    GbbSkillSyncBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    GbbSelectableSkillSyncData data;
    data.m_head.m_session02 = static_cast<char>(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_skills08 = *skills;
    CPacketGbbSelectableSkillSync packet(&data);
    for (unsigned int target = 0; target < count; ++target) {
        if (target != session) {
            g_14157f0b0->SendTo(&packet, target, 1);
        }
    }
}

CPacketGbbSelectableSkillSync::CPacketGbbSelectableSkillSync(const GbbSelectableSkillSyncData* data)
    : NetPacketBase(data, sizeof(GbbSelectableSkillSyncData)) {
}

// Out of line: Request calls 0x140217440.
CPacketGbbSelectableSkillSync::~CPacketGbbSelectableSkillSync() {
}

CPacketGbbSelectableSkillSync* CPacketGbbSelectableSkillSync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbSelectableSkillSync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
