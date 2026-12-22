#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/MatchingLobby/INetworkEvent.h"
#include "Game/MatchingLobby/MemberProfile.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// RTTI: NeRoomEvent : INetworkEvent (vtable 0x14109ab10), plus
// Singleton<NeRoomEvent> at +0x40 (vtable 0x14109ab78, instance
// dat_14158b348). Sends the own profile blocks when a member enters or
// leaves (GUESS); receivers store them in the network manager's table.
class NeRoomEvent : public INetworkEvent, public XG::Singleton<NeRoomEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;
        MemberProfileData m_data08;
    };

    NeRoomEvent();
    ~NeRoomEvent() override {}

    void vf01() override;                          // 0x14046a5f0
    void vf03(Job::HandlePrefix* job) override;    // 0x14046a980
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x14046a450
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x14001fa10 (1)
    int vf08() override;                           // ICF 0x14001f590

    // GUESS: name. Forwards with the flag set.
    void Request(int target, int value);           // 0x14046a970

private:
    // Not implemented: it reads the save system.
    void Func46A690(int target, int flag, int value);

    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeRoomEvent::Entry) == 0x168, "queue stride");
static_assert(sizeof(NeRoomEvent) == 0x60, "queue is the last member");

inline void NeRoomEvent::vf01() {
    INetworkEvent::vf01();
    std::vector<Entry> empty;
    m_queue48.swap(empty);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
