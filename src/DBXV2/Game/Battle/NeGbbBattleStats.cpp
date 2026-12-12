#include "Game/Battle/NeGbbBattleStats.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle system (dat_1415681c0).
struct GbbBattleStatsBattleSystem {
    int IsGbb();  // sub_140155f70
};
extern GbbBattleStatsBattleSystem* g_1415681c0;

// GUESS: names. Per-player battle counters (dat_14157f0b8, 0xbd8 bytes per
// player slot). Every method locks the object and ignores slots above 13.
struct GbbBattleStatsTable {
    void AddKeyed(int player, int key);  // sub_140178ed0: counts per key
    void AddBd0(int player);             // sub_1401778d0
    void AddBd4(int player);             // sub_140179000
    void AddBd8(int player);             // sub_140178d90
    void AddBdc(int player);             // sub_140177770
    void AddBe0(int player);             // sub_140178e70
};
extern GbbBattleStatsTable* g_14157f0b8;

NeGbbBattleStats::NeGbbBattleStats() {
    vf01();
}

int NeGbbBattleStats::GetPacketType() {
    return 0x7a;
}

// Applies a received increment to the local counters.
int NeGbbBattleStats::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbBattleStatsData* data = static_cast<const GbbBattleStatsData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    int player = data->m_player0a;
    switch (data->m_kind08) {
    case 0:
        g_14157f0b8->AddKeyed(player, data->m_key0c);
        return 1;
    case 1:
        g_14157f0b8->AddBd0(player);
        return 1;
    case 2:
        g_14157f0b8->AddBd4(player);
        return 1;
    case 3:
        g_14157f0b8->AddBd8(player);
        return 1;
    case 4:
        g_14157f0b8->AddBdc(player);
        return 1;
    case 5:
        g_14157f0b8->AddBe0(player);
        return 1;
    }
    return 0;
}

// Queues an increment while connected in the Gbb mode.
void NeGbbBattleStats::Request(int kind, int player, int key, int unknown10, int unknown14) {
    if (!g_14157f0b0->IsConnected() || kind == -1 || !g_1415681c0->IsGbb()) {
        return;
    }
    MonitorLock lock(m_monitor08);
    GbbBattleStatsData data;
    data.m_kind08 = static_cast<short>(kind);
    data.m_player0a = static_cast<short>(player);
    data.m_key0c = key;
    data.m_unknown10 = unknown10;
    data.m_unknown14 = unknown14;
    m_queue48.push_back(data);
}

// Broadcasts every queued increment, then empties the queue.
void NeGbbBattleStats::vf04(Job::HandlePrefix* job) {
    GbbBattleStatsBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    MonitorLock lock(m_monitor08);
    for (GbbBattleStatsData data : m_queue48) {
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketGbbBattleStats packet(&data);
        g_14157f0b0->Send(&packet, 8, 1);
    }
    m_queue48.clear();
}

CPacketGbbBattleStats::CPacketGbbBattleStats(const GbbBattleStatsData* data)
    : NetPacketBase(data, sizeof(GbbBattleStatsData)) {
}

// Out of line: vf04 calls 0x140214780. PARTIAL: the retail deleting destructor
// 0x140214790 inlines it. Defining the packet members in a translation unit of
// their own built with /Ob2 gives both (all 11 functions exact).
CPacketGbbBattleStats::~CPacketGbbBattleStats() {
}

CPacketGbbBattleStats* CPacketGbbBattleStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbBattleStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
