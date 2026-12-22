#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/MatchingLobby/INetworkEvent.h"
#include "Game/MatchingLobby/MemberProfile.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// RTTI: NeProfileTournamentEvent : INetworkBroadcast (vtable 0x14109a550), plus
// Singleton<NeProfileTournamentEvent> at +0x40 (vtable 0x14109a5b8, instance
// dat_14158b358). Sends the tournament block of a profile to another session.
class NeProfileTournamentEvent : public INetworkBroadcast, public XG::Singleton<NeProfileTournamentEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;
        ProfileTournamentData m_data08;
    };

    NeProfileTournamentEvent();
    ~NeProfileTournamentEvent() override {}

    void vf01() override;                          // 0x140467f70
    void vf03(Job::HandlePrefix* job) override;    // 0x140468eb0
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x140467be0: not written
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x140087030 (8)
    int vf08() override;                           // ICF 0x14001f590
    int vf09(NetPacketBase* packet) override;      // 0x1404671a0

private:
    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeProfileTournamentEvent::Entry) == 0x108, "queue stride");
static_assert(sizeof(NeProfileTournamentEvent) == 0x60, "queue is the last member");

inline void NeProfileTournamentEvent::vf01() {
    INetworkBroadcast::vf01();
    std::vector<Entry> empty;
    m_queue48.swap(empty);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
