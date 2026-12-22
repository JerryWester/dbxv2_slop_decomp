#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/MatchingLobby/INetworkEvent.h"
#include "Game/MatchingLobby/MemberProfile.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// RTTI: NeProfileRecordEvent : INetworkBroadcast (vtable 0x14109a4c8), plus
// Singleton<NeProfileRecordEvent> at +0x40 (vtable 0x14109a530, instance
// dat_14158b360). Sends the record block of a profile to another session.
class NeProfileRecordEvent : public INetworkBroadcast, public XG::Singleton<NeProfileRecordEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;
        ProfileRecordData m_data08;
    };

    NeProfileRecordEvent();
    ~NeProfileRecordEvent() override {}

    void vf01() override;                          // 0x140467ed0
    void vf03(Job::HandlePrefix* job) override;    // 0x140468c60
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x1404673d0: not written
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x140087030 (8)
    int vf08() override;                           // ICF 0x14001f590
    int vf09(NetPacketBase* packet) override;      // 0x140467110

private:
    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeProfileRecordEvent::Entry) == 0x1e0, "queue stride");
static_assert(sizeof(NeProfileRecordEvent) == 0x60, "queue is the last member");

inline void NeProfileRecordEvent::vf01() {
    INetworkBroadcast::vf01();
    std::vector<Entry> empty;
    m_queue48.swap(empty);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
