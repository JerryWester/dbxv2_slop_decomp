#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x7b payload (0x0c bytes).
struct GbbCauseDamageStatsData {
    GbbCauseDamageStatsData() {
        std::memset(&m_head, 0, sizeof(m_head));
        m_head.m_type00 = 0x7b;
        m_head.m_session02 = -1;
        m_damage08 = 0.0f;
    }

    NetPacketHead m_head;  // type 0x7b
    float m_damage08;
};
static_assert(sizeof(GbbCauseDamageStatsData) == 0x0c, "observed payload size");

// CPacketGbbCauseDamageStats : NetPacketBase (vtable dat_140f8ec20).
class CPacketGbbCauseDamageStats : public NetPacketBase {
public:
    CPacketGbbCauseDamageStats(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbCauseDamageStats(const GbbCauseDamageStatsData* data);
    ~CPacketGbbCauseDamageStats() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbCauseDamageStats* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbCauseDamageStats : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8eb48), plus Singleton<NeGbbCauseDamageStats> at +0x40 (vtable
// dat_140f8ebc0 in the constructor; instance dat_14157f950). Damage caused by
// remote players is summed per slot and sent to its owner at intervals.
class NeGbbCauseDamageStats : public INetworkBroadcast,
                              public XG::Singleton<NeGbbCauseDamageStats> {
public:
    NeGbbCauseDamageStats();
    ~NeGbbCauseDamageStats() override {}

    void vf01() override;                        // 0x140214b10
    void vf04(Job::HandlePrefix* job) override;  // 0x140214c30
    int vf06(NetPacketBase* packet) override;    // 0x1402149f0
    int GetPacketType() override;                // 0x1402149e0
    int vf10() override;                         // ICF ret_1_14001FA10

    void Request(int player, float damage);  // 0x140214b40

private:
    enum { kPlayerCount = 6 };

    struct Pending {
        Pending() { Clear(); }
        void Clear() { m_damage00 = 0.0f; m_timer04 = 0.0f; }

        float m_damage00;
        float m_timer04;  // seconds until the sum is sent
    };

    void Apply(int player, float damage);  // 0x140214a70

    Pending m_pending48[kPlayerCount];  // +0x48
};

// Inlined into the constructor.
inline void NeGbbCauseDamageStats::vf01() {
    INetworkBroadcast::vf01();
    for (int i = 0; i < kPlayerCount; ++i) {
        m_pending48[i].Clear();
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
