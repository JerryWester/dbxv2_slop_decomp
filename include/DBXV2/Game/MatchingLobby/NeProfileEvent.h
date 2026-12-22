#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/MatchingLobby/INetworkEvent.h"
#include "Game/MatchingLobby/MemberProfile.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// RTTI: NeProfileEvent : INetworkBroadcast (vtable 0x14109a440), plus
// Singleton<NeProfileEvent> at +0x40 (vtable 0x14109a4a8, instance
// dat_14158b368). Sends profile blocks to another session.
class NeProfileEvent : public INetworkBroadcast, public XG::Singleton<NeProfileEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;
        ProfileData m_data08;
    };

    NeProfileEvent();
    ~NeProfileEvent() override {}

    void vf01() override;                          // 0x140467e30
    void vf03(Job::HandlePrefix* job) override;    // 0x140468a20
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x140467230: not written
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x140087030 (8)
    int vf08() override;                           // ICF 0x14001f590
    int vf09(NetPacketBase* packet) override;      // 0x140467080

private:
    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeProfileEvent::Entry) == 0x128, "queue stride");
static_assert(sizeof(NeProfileEvent) == 0x60, "queue is the last member");

inline void NeProfileEvent::vf01() {
    INetworkBroadcast::vf01();
    std::vector<Entry> empty;
    m_queue48.swap(empty);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
