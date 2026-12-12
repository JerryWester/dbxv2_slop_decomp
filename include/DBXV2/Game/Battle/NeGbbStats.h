#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: one Gbb statistics report. The four values reach sub_1407f9fd0
// (dat_14157f958) unchanged; their meaning is unidentified. The
// empty user constructor matters: as a payload member without one it brings
// the /GS cookie back into vf04.
struct GbbStatsEntry {
    GbbStatsEntry() {}

    int m_unknown00;
    int m_unknown04;
    int m_unknown08;
    int m_unknown0c;
};
static_assert(sizeof(GbbStatsEntry) == 0x10, "observed queue stride");

// Packet type 0x74 payload (0x18 bytes).
struct GbbStatsData {
    GbbStatsData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x74;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x74
    GbbStatsEntry m_stats08;
};
static_assert(sizeof(GbbStatsData) == 0x18, "observed payload size");

// CPacketGbbStats : NetPacketBase (vtable dat_140f8fb98).
class CPacketGbbStats : public NetPacketBase {
public:
    CPacketGbbStats(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbStats(const GbbStatsData* data);
    ~CPacketGbbStats() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbStats* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbStats : INetworkBroadcast : INetworkEvent (vtable dat_140f8fac0), plus
// Singleton<NeGbbStats> at +0x40 (vtable dat_140f8fb38 in the constructor;
// instance dat_1415811e0). Reports are queued under the monitor and broadcast
// on the next update.
class NeGbbStats : public INetworkBroadcast, public XG::Singleton<NeGbbStats> {
public:
    NeGbbStats();
    ~NeGbbStats() override {}

    // ICF body shared_vfunc_140214500 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        m_queue48.clear();
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x1402177c0
    int vf06(NetPacketBase* packet) override;  // 0x140217690
    int GetPacketType() override;              // 0x140217680
    int vf10() override;                       // ICF ret_1_14001FA10

    // 0x1402176f0
    void Request(int unknown00, int unknown04, int unknown08, int unknown0c);

private:
    std::vector<GbbStatsEntry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
