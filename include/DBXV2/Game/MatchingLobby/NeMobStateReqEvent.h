#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/MatchingLobby/INetworkEvent.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// Packet type 2 payload (8 bytes): only the common head.
struct MobStateReqData {
    MobStateReqData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 2;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 2
};
static_assert(sizeof(MobStateReqData) == 0x08, "observed payload size");

// RTTI: NeMobStateReqEvent : INetworkEvent (vtable 0x141099eb0), plus
// Singleton<NeMobStateReqEvent> at +0x40 (vtable 0x141099f18, instance
// dat_14158b370). Asks another session for its character entry; the answer
// is sent by NeMobStateRecvEvent.
class NeMobStateReqEvent : public INetworkEvent, public XG::Singleton<NeMobStateReqEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;          // 3
        MobStateReqData m_data08;
    };

    NeMobStateReqEvent();
    ~NeMobStateReqEvent() override {}

    // ICF body shared_vfunc_140203AC0 (inlined into the constructor).
    void vf01() override {
        INetworkEvent::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf03(Job::HandlePrefix* job) override;    // 0x140465ee0
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x140465db0
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x140088800 (2)
    int vf08() override;                           // ICF 0x14001f590

    void Request(int target);  // 0x140465e40, GUESS: name

private:
    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeMobStateReqEvent) == 0x60, "queue is the last member");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
