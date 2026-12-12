#include "Game/Battle/NeGbbMsPointRallySync.h"
#include "Game/Battle/NeGbbMsCommonSyncReply.h"

namespace XG {
namespace Game {
namespace Battle {

// Declaration view. GUESS: name.
class GBBMissionPointRally : public GBBMissionCommon {
public:
    void FillSync(GbbMsPointRallySyncData* data);  // sub_1401abae0
};

extern GbbMissionBattleSystem* g_1415681c0;

NeGbbMsPointRallySync::NeGbbMsPointRallySync() {
    vf01();
}

int NeGbbMsPointRallySync::GetPacketType() {
    return 0x78;
}

// Applies a received state and replies to the host.
int NeGbbMsPointRallySync::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbMsPointRallySyncData* data =
        static_cast<const GbbMsPointRallySyncData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbMissionBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    if (data->m_key08.m_unknown02 != 0) {
        return 0;
    }
    if (system->m_missionsf2b0.ApplySync(data)) {
        XG::Singleton<NeGbbMsCommonSyncReply>::GetInstancePtr()->Request(data->m_key08.m_mission01,
                                                                        data->m_key08.m_unknown02);
    }
    return 1;
}

// Queues the mission's state for every other session slot.
void NeGbbMsPointRallySync::Request(GBBMissionPointRally* mission) {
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
            GbbMsPointRallySyncData data;
            data.m_head.SetSession(session);
            data.m_head.m_sequence04 = NextSequence();
            mission->FillSync(&data);
            Entry entry;
            entry.m_target00 = target;
            entry.m_data04 = data;
            m_queue48.push_back(entry);
        }
    }
}

// Sends the oldest queued entry.
void NeGbbMsPointRallySync::vf04(Job::HandlePrefix* job) {
    MonitorLock lock(m_monitor08);
    if (m_queue48.size() != 0) {
        std::vector<Entry>::iterator entry = m_queue48.begin();
        {
            CPacketGbbMsPointRallySync packet(&entry->m_data04);
            g_14157f0b0->SendTo(&packet, entry->m_target00, 1);
        }
        m_queue48.erase(entry);
    }
}

CPacketGbbMsPointRallySync::CPacketGbbMsPointRallySync(const GbbMsPointRallySyncData* data)
    : NetPacketBase(data, sizeof(GbbMsPointRallySyncData)) {
}

// Out of line: vf04 calls 0x140219b10. PARTIAL: the retail deleting
// destructor 0x140219b20 inlines it (see CPacketGbbBattleStats).
CPacketGbbMsPointRallySync::~CPacketGbbMsPointRallySync() {
}

CPacketGbbMsPointRallySync* CPacketGbbMsPointRallySync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsPointRallySync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
