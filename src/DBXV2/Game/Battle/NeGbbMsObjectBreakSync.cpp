#include "Game/Battle/NeGbbMsObjectBreakSync.h"
#include "Game/Battle/NeGbbMsCommonSyncReply.h"

namespace XG {
namespace Game {
namespace Battle {

// Declaration view. GUESS: name.
class GBBMissionObjectBreak : public GBBMissionCommon {
public:
    void FillSync(GbbMsObjectBreakSyncData* data);  // sub_1401a79a0
};

extern GbbMissionBattleSystem* g_1415681c0;

NeGbbMsObjectBreakSync::NeGbbMsObjectBreakSync() {
    vf01();
}

int NeGbbMsObjectBreakSync::GetPacketType() {
    return 0x79;
}

// Applies a received state and replies to the host.
int NeGbbMsObjectBreakSync::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbMsObjectBreakSyncData* data =
        static_cast<const GbbMsObjectBreakSyncData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbMissionBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    if (data->m_key08.m_unknown02 != 1) {
        return 0;
    }
    if (system->m_missionsf2b0.ApplySync(data)) {
        XG::Singleton<NeGbbMsCommonSyncReply>::GetInstancePtr()->Request(data->m_key08.m_mission01,
                                                                        data->m_key08.m_unknown02);
    }
    return 1;
}

// Queues the mission's state for every other session slot.
void NeGbbMsObjectBreakSync::Request(GBBMissionObjectBreak* mission) {
    if (mission == nullptr) {
        return;
    }
    if (!g_1415681c0->IsGbb() || !g_14157f0b0->IsHost()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    MonitorLock lock(m_monitor08);
    for (unsigned int target = 0; target < count; ++target) {
        if (session != target) {
            GbbMsObjectBreakSyncData data;
            data.Reset();
            data.m_head.SetSession(session);
            data.m_head.m_sequence04 = NextSequence();
            mission->FillSync(&data);
            Entry entry = {static_cast<int>(target), data};
            m_queue48.push_back(entry);
        }
    }
}

// Sends the oldest queued entry.
void NeGbbMsObjectBreakSync::vf04(Job::HandlePrefix* job) {
    MonitorLock lock(m_monitor08);
    if (m_queue48.size() != 0) {
        std::vector<Entry>::iterator entry = m_queue48.begin();
        {
            CPacketGbbMsObjectBreakSync packet(&entry->m_data04);
            g_14157f0b0->SendTo(&packet, entry->m_target00, 1);
        }
        m_queue48.erase(entry);
    }
}

CPacketGbbMsObjectBreakSync::CPacketGbbMsObjectBreakSync(const GbbMsObjectBreakSyncData* data)
    : NetPacketBase(data, sizeof(GbbMsObjectBreakSyncData)) {
}

// Out of line: vf04 calls 0x140219170. PARTIAL: the retail deleting
// destructor 0x140219180 inlines it (see CPacketGbbBattleStats).
CPacketGbbMsObjectBreakSync::~CPacketGbbMsObjectBreakSync() {
}

CPacketGbbMsObjectBreakSync* CPacketGbbMsObjectBreakSync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsObjectBreakSync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
