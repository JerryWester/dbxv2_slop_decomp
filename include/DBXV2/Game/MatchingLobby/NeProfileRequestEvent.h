#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/MatchingLobby/INetworkEvent.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// Packet type 7 payload (12 bytes).
struct ProfileRequestData {
    ProfileRequestData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 7;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;       // type 7
    unsigned char m_blocks08;   // GUESS: name. Bits 1, 2 and 4 select what the answer sends
};
static_assert(sizeof(ProfileRequestData) == 0x0c, "observed payload size");

// RTTI: NeProfileRequestEvent : INetworkEvent (vtable 0x14109a868), plus
// Singleton<NeProfileRequestEvent> at +0x40 (vtable 0x14109a8d0, instance
// dat_14158b350). Asks another session for its profile blocks.
class NeProfileRequestEvent : public INetworkEvent, public XG::Singleton<NeProfileRequestEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;
        ProfileRequestData m_data08;
    };

    NeProfileRequestEvent();
    ~NeProfileRequestEvent() override {}

    // ICF body 0x140222b60 (inlined into the constructor).
    void vf01() override {
        INetworkEvent::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf03(Job::HandlePrefix* job) override;    // 0x140469ca0
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x140469980: takes the save reference, not written
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x140087050 (7)
    int vf08() override;                           // ICF 0x14001f590

    // GUESS: names. Queue a request for the blocks of one bit.
    void RequestBlock1(int flag, int target);
    void RequestBlock2(int flag, int target);
    void RequestBlock4(int flag, int target);

private:
    void Request(unsigned char blocks, int flag, int target);

    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeProfileRequestEvent::Entry) == 0x14, "queue stride");
static_assert(sizeof(NeProfileRequestEvent) == 0x60, "queue is the last member");

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
