#pragma once
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Lobby/LobbyCharaEntry.h"
#include "Game/MatchingLobby/INetworkEvent.h"
#include "Game/MatchingLobby/MemberProfile.h"

namespace XG {
namespace Game {
namespace MatchingLobby {

// Payload (0x160 bytes) of the member state packet. The same blocks as in
// MemberProfileData in another order, each with its own valid flag.
struct MobStateRecvData {
    NetPacketHead m_head;
    ProfileStatus m_status08;
    ProfileBlock5c m_blocke8;
    ProfileBlock14 m_block144;
    unsigned char m_flags158;  // 1: status, 2: block5c, 4: block14
};
static_assert(sizeof(MobStateRecvData) == 0x160, "observed payload size");

// RTTI: NeMobStateRecvEvent : INetworkEvent (vtable 0x141099cd0), plus
// Singleton<NeMobStateRecvEvent> at +0x40 (vtable 0x141099d38, instance
// dat_14158b378). Sends the own profile blocks, all of them as the answer to
// NeMobStateReqEvent or a single one after an edit; receivers store them in
// the network manager's member table.
class NeMobStateRecvEvent : public INetworkEvent, public XG::Singleton<NeMobStateRecvEvent> {
public:
    struct Entry {
        int m_target00;
        int m_flag04;
        int m_mode08;           // 1: NetworkManager::Queue, otherwise its Send flag
        MobStateRecvData m_data10;
    };

    NeMobStateRecvEvent();
    ~NeMobStateRecvEvent() override {}

    void vf01() override;                          // 0x140465270
    void vf03(Job::HandlePrefix* job) override;    // 0x140465850
    int vf04(NetPacketBase* packet) override;      // ICF 0x14001f590
    int vf05(NetPacketBase* packet) override;      // 0x1404650c0
    int vf06() override;                           // ICF 0x14001f590
    int GetPacketType() override;                  // ICF 0x140088f10
    int vf08() override;                           // ICF 0x14001f590

    // GUESS: names. Queue the blocks of an entry: one block for everybody or
    // all of them for one session.
    void RequestBlock5c(const Lobby::LobbyCharaEntry* entry, int value);         // 0x1404657d0
    void RequestTo(const Lobby::LobbyCharaEntry* entry, int target, int value);  // 0x140465800
    void RequestBlock14(const Lobby::LobbyCharaEntry* entry, int value);         // 0x140465820

private:
    // Not implemented: it reads the save system.
    void Func465500(const Lobby::LobbyCharaEntry* entry, int target, int value, int mode,
                    unsigned char flags);
    void SendData(const MobStateRecvData* source, int flag, int target, int mode);  // 0x140465310

    std::vector<Entry> m_queue48;  // +0x48
};
static_assert(sizeof(NeMobStateRecvEvent::Entry) == 0x170, "queue stride");
static_assert(sizeof(NeMobStateRecvEvent) == 0x60, "queue is the last member");

inline void NeMobStateRecvEvent::vf01() {
    INetworkEvent::vf01();
    std::vector<Entry> empty;
    m_queue48.swap(empty);
}

}  // namespace MatchingLobby
}  // namespace Game
}  // namespace XG
