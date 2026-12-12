#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/GBBMissionCommon.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

class GBBMissionObjectBreak;

// Packet type 0x79 payload (0x14 bytes).
struct GbbMsObjectBreakSyncData {
    // Not a constructor: Request keeps the /GS cookie for this local.
    void Reset() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x79;
        m_key08.Reset();
        m_unknown10 = -1;
    }

    NetPacketHead m_head;  // type 0x79
    GbbMissionKey m_key08;
    short m_unknown10;
    short m_unknown12;
};
static_assert(sizeof(GbbMsObjectBreakSyncData) == 0x14, "observed payload size");

// CPacketGbbMsObjectBreakSync : NetPacketBase (vtable dat_140f90310).
class CPacketGbbMsObjectBreakSync : public NetPacketBase {
public:
    CPacketGbbMsObjectBreakSync(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbMsObjectBreakSync(const GbbMsObjectBreakSyncData* data);
    ~CPacketGbbMsObjectBreakSync() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbMsObjectBreakSync* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbMsObjectBreakSync : INetworkBroadcast : INetworkEvent (vtable
// dat_140f90238), plus Singleton<NeGbbMsObjectBreakSync> at +0x40 (vtable
// dat_140f902b0 in the constructor; instance dat_141581260). The host
// queues the state of an object-break mission for every other session slot and
// sends one queued entry per update.
class NeGbbMsObjectBreakSync : public INetworkBroadcast,
                             public XG::Singleton<NeGbbMsObjectBreakSync> {
public:
    NeGbbMsObjectBreakSync();
    ~NeGbbMsObjectBreakSync() override {}

    // ICF body shared_vfunc_140214500 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        m_queue48.clear();
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x140219080
    int vf06(NetPacketBase* packet) override;    // 0x140218ea0
    int GetPacketType() override;                // 0x140218e90

    // GUESS: name. Host only.
    void Request(GBBMissionObjectBreak* mission);  // 0x140218f20

private:
    struct Entry {
        int m_target00;
        GbbMsObjectBreakSyncData m_data04;
    };

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
