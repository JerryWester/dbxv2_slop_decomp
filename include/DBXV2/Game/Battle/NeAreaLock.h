#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packet type 0x46 payload (12 bytes). The head matches the other battle
// broadcast packets: type byte, session byte (+0x02) and sequence (+0x04).
struct AreaLockData {
    unsigned char m_type00;      // 0x46
    unsigned char m_unknown01;
    unsigned char m_session02;   // network manager +0x50 (0xff when queued)
    unsigned char m_unknown03;
    int m_sequence04;            // INetworkEvent::NextSequence()
    short m_area08;
    short m_mode0a;              // 2 unlocks, anything else locks

    // An int parameter keeps the retail dword load of the session before the
    // byte store.
    void SetSession(int session) { m_session02 = static_cast<unsigned char>(session); }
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
    void vf04() override;
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;

    void Request(short area, short mode);  // 0x140203b40

private:
    // Inlined into vf04. The payload is a by-value parameter: a local copy
    // whose address reaches the packet constructor gets a /GS cookie, which
    // retail vf04 does not have.
    void Broadcast(AreaLockData data) {
        data.SetSession(g_14157f0b0->m_session50);
        data.m_sequence04 = NextSequence();
        CPacketAreaLock packet(&data);
        g_14157f0b0->Send(&packet, 3, 1);
    }
    void SendTo(int target, AreaLockData data) {
        data.SetSession(g_14157f0b0->m_session50);
        data.m_sequence04 = NextSequence();
        CPacketAreaLock packet(&data);
        g_14157f0b0->SendTo(&packet, target, 1);
    }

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
