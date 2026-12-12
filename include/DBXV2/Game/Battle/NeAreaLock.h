#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x46 payload (12 bytes). The empty user constructor matters:
// vf04 copies the payload into locals whose address reaches the packet
// constructor, and MSVC /GS only skips such pointer-free locals when their
// type has a constructor (retail vf04 has no security cookie). Request
// clears it with memset.
struct AreaLockData {
    AreaLockData() {}

    NetPacketHead m_head;  // type 0x46
    short m_area08;
    short m_mode0a;        // 2 unlocks, anything else locks
};
static_assert(sizeof(AreaLockData) == 0x0c, "observed payload size");

// RTTI 0x140f8bb58: CPacketAreaLock : NetPacketBase : INetPacket (0x18 bytes).
// The packet factory table (dat_141489930) pairs Create with type 0x46.
class CPacketAreaLock : public NetPacketBase {
public:
    CPacketAreaLock(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAreaLock(const AreaLockData* data);
    ~CPacketAreaLock() override;
    static CPacketAreaLock* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// RTTI 0x140f8ba80: NeAreaLock : INetworkBroadcast : INetworkEvent, plus
// Singleton<NeAreaLock> at +0x40 (vtable 0x140f8baf8, instance
// dat_141581960). Area lock/unlock requests are queued under the monitor and
// broadcast on the next update.
class NeAreaLock : public INetworkBroadcast, public XG::Singleton<NeAreaLock> {
public:
    struct Entry {
        int m_target;          // -1: broadcast
        AreaLockData m_data;
    };

    NeAreaLock();
    ~NeAreaLock() override {}

    // ICF body shared_vfunc_140203AC0 (inlined into the constructor).
    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;

    void Request(short area, short mode);  // 0x140203b40

private:
    // Inlined into Request; the early return duplicates the unlock as in retail.
    void Queue(int target, const AreaLockData& data) {
        MonitorLock lock(m_monitor08);
        if (!g_14157f0b0->IsConnected()) {
            return;
        }
        Entry entry;
        entry.m_target = target;
        entry.m_data = data;
        m_queue48.push_back(entry);
    }

    std::vector<Entry> m_queue48;  // +0x48
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
