#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x7a payload (0x18 bytes); also the queued element.
struct GbbBattleStatsData {
    GbbBattleStatsData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x7a;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x7a
    short m_kind08;        // counter selector, 0..5 (see NeGbbBattleStats::vf06)
    short m_player0a;      // player slot, below 14
    int m_key0c;           // GUESS: name. Lookup key of kind 0
    int m_unknown10;
    int m_unknown14;
};
static_assert(sizeof(GbbBattleStatsData) == 0x18, "observed payload size");

// CPacketGbbBattleStats : NetPacketBase (vtable dat_140f8ea10).
class CPacketGbbBattleStats : public NetPacketBase {
public:
    CPacketGbbBattleStats(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbBattleStats(const GbbBattleStatsData* data);
    ~CPacketGbbBattleStats() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbBattleStats* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbBattleStats : INetworkBroadcast : INetworkEvent (vtable dat_140f8e938),
// plus Singleton<NeGbbBattleStats> at +0x40 (vtable dat_140f8e9b0 in the
// constructor; instance dat_1415810f8). Counter increments are queued under the
// monitor and broadcast on the next update.
class NeGbbBattleStats : public INetworkBroadcast, public XG::Singleton<NeGbbBattleStats> {
public:
    NeGbbBattleStats();
    ~NeGbbBattleStats() override {}

    // ICF body shared_vfunc_140214500 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        m_queue48.clear();
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140214630
    int vf06(NetPacketBase* packet) override;  // 0x1402143f0
    int GetPacketType() override;              // 0x1402143e0
    int vf10() override;                       // ICF ret_1_14001FA10

    // 0x140214520
    void Request(int kind, int player, int key, int unknown10, int unknown14);

private:
    std::vector<GbbBattleStatsData> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
