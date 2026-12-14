#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x52, 0x4c bytes. GUESS: the hit description is
// still opaque; it is copied whole between the queues and the packets. The
// constructor (no callers here) keeps the copies from being /GS buffers.
struct HitData {
    HitData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x52;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x52
    int m_unknown08;
    int m_unknown0c;
    int m_unknown10;
    int m_unknown14;
    int m_unknown18;
    int m_unknown1c;
    int m_unknown20;
    int m_unknown24;
    int m_unknown28;
    int m_unknown2c;
    int m_unknown30;
    int m_unknown34;
    int m_unknown38;
    int m_unknown3c;
    int m_unknown40;
    int m_unknown44;
    int m_unknown48;
};
static_assert(sizeof(HitData) == 0x4c, "observed payload size");

// CPacketHit : NetPacketBase (vtable dat_140f90848, type 0x52).
class CPacketHit : public NetPacketBase {
public:
    CPacketHit(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketHit(const HitData* data);
    ~CPacketHit() override;
    static CPacketHit* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeHit : INetworkBroadcast : INetworkEvent (vtable dat_140f90770), plus
// Singleton<NeHit> at +0x40 (vtable dat_140f907e8 in the constructor;
// instance dat_141580bf8). Sends hits to other players and collects the
// hits they send.
class NeHit : public INetworkBroadcast, public XG::Singleton<NeHit> {
public:
    // A queued hit and the session slot it goes to.
    struct Entry {
        Entry(int target, const HitData& data, int flag) : m_target00(target), m_data04(data), m_flag50(flag) {}

        int m_target00;
        HitData m_data04;
        int m_flag50;  // last argument of SendTo
    };

    NeHit();  // 0x14021a380
    ~NeHit() override {
        m_queue48.clear();
        m_received60.clear();
    }

    // Inlined into the constructor; the out-of-line copy is 0x14021a6a0.
    void vf01() override {
        INetworkBroadcast::vf01();
        m_queue48.clear();
        m_received60.clear();
    }
    void vf04(Job::HandlePrefix* job) override;  // 0x14021a7c0
    int vf06(NetPacketBase* packet) override;    // 0x14021a5f0
    int GetPacketType() override;                // 0x14021a5e0
    int vf10() override;                         // ICF ret_1 0x14001fa10

    // GUESS: names.
    void ClearReceived();                                    // 0x14021a5a0
    void GetReceived(std::vector<HitData>& out);             // 0x14021a5b0
    void Request(int target, const HitData& data, int flag);  // 0x14021a6d0

private:
    std::vector<Entry> m_queue48;       // +0x48
    std::vector<HitData> m_received60;  // +0x60
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
