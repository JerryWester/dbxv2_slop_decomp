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

class GBBMissionPointRally;

// Packet type 0x78 payload (0x94 bytes).
struct GbbMsPointRallySyncData {
    GbbMsPointRallySyncData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x78;
        m_key08.Reset();
        m_count10 = 0;
        std::memset(m_values14, 0xff, sizeof(m_values14));
    }

    NetPacketHead m_head;  // type 0x78
    GbbMissionKey m_key08;
    signed char m_count10;  // used entries of m_values14
    unsigned char m_unknown11[3];
    short m_values14[64];   // one value per rally object (its +0x58)
};
static_assert(sizeof(GbbMsPointRallySyncData) == 0x94, "observed payload size");

// CPacketGbbMsPointRallySync : NetPacketBase (vtable dat_140f90570).
class CPacketGbbMsPointRallySync : public NetPacketBase {
public:
    CPacketGbbMsPointRallySync(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketGbbMsPointRallySync(const GbbMsPointRallySyncData* data);
    ~CPacketGbbMsPointRallySync() override;
    int vf01() override;  // ICF shared_vfunc_14020EF10 (Gbb packets)
    static CPacketGbbMsPointRallySync* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeGbbMsPointRallySync : INetworkBroadcast : INetworkEvent (vtable
// dat_140f90498), plus Singleton<NeGbbMsPointRallySync> at +0x40 (vtable
// dat_140f90510 in the constructor; instance dat_141581268). The host
// queues the state of an point-rally mission for every other session slot and
// sends one queued entry per update.
class NeGbbMsPointRallySync : public INetworkBroadcast,
                             public XG::Singleton<NeGbbMsPointRallySync> {
public:
    NeGbbMsPointRallySync();
    ~NeGbbMsPointRallySync() override {}

    // ICF body shared_vfunc_140214500 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        m_queue48.clear();
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x1402199c0
    int vf06(NetPacketBase* packet) override;    // 0x140219710
    int GetPacketType() override;                // 0x140219700

    // GUESS: name. Host only.
    void Request(GBBMissionPointRally* mission);  // 0x140219790

private:
    struct Entry {
        int m_target00;
        GbbMsPointRallySyncData m_data04;
    };

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
