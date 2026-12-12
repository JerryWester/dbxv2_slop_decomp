#include "Game/Battle/NeGbbStats.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Handler at battle system +0xd5e0.
struct GbbStatsHandler {
    void Receive(const GbbStatsData* data);  // sub_1401a2fe0
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbStatsBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xd5e0];
    GbbStatsHandler m_handlerd5e0;  // +0xd5e0
};
extern GbbStatsBattleSystem* g_1415681c0;

NeGbbStats::NeGbbStats() {
    vf01();
}

int NeGbbStats::GetPacketType() {
    return 0x74;
}

// Forwards a received report to the battle system.
int NeGbbStats::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbStatsData* data = static_cast<const GbbStatsData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbStatsBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    system->m_handlerd5e0.Receive(data);
    return 1;
}

// Queues a report while connected in the Gbb mode.
void NeGbbStats::Request(int unknown00, int unknown04, int unknown08, int unknown0c) {
    if (!g_14157f0b0->IsConnected() || g_1415681c0 == nullptr || !g_1415681c0->IsGbb()) {
        return;
    }
    MonitorLock lock(m_monitor08);
    GbbStatsEntry entry;
    entry.m_unknown00 = unknown00;
    entry.m_unknown04 = unknown04;
    entry.m_unknown08 = unknown08;
    entry.m_unknown0c = unknown0c;
    m_queue48.push_back(entry);
}

// Broadcasts every queued report, then empties the queue.
// PARTIAL: ours inlines ~CPacketGbbStats (see below). With an out-of-line
// destructor (85.5%) only the home slots of the saved rbp and the lock (swapped
// in retail) and the matching epilogue form remain.
void NeGbbStats::vf04() {
    GbbStatsBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    MonitorLock lock(m_monitor08);
    for (const GbbStatsEntry& entry : m_queue48) {
        GbbStatsData data;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        data.m_stats08.m_unknown00 = entry.m_unknown00;
        data.m_stats08.m_unknown04 = entry.m_unknown04;
        data.m_stats08.m_unknown08 = entry.m_unknown08;
        data.m_stats08.m_unknown0c = entry.m_unknown0c;
        CPacketGbbStats packet(&data);
        g_14157f0b0->Send(&packet, 7, 1);
    }
    m_queue48.clear();
}

CPacketGbbStats::CPacketGbbStats(const GbbStatsData* data)
    : NetPacketBase(data, sizeof(GbbStatsData)) {
}

// The retail deleting destructor 0x140217940 inlines this body while vf04
// calls the out-of-line copy 0x140217930; no tried form gives both. Inline is
// kept because it makes the deleting destructor exact (as for CPacketAreaLock).
inline CPacketGbbStats::~CPacketGbbStats() {
}

CPacketGbbStats* CPacketGbbStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
