#pragma once
#include <vector>
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/CPacketAvater.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game {
namespace Lobby { struct LobbyCharaEntry; }
namespace Battle {

// Packet type 0x17 payload (0xac bytes); the body is decoded into a lobby
// character entry by 0x1402048a0.
struct AvaterData {
    void Decode(Lobby::LobbyCharaEntry* entry) const;  // sub_1402048a0 (GUESS: name)
    NetPacketHead m_head;
    unsigned char m_body08[0xa4];
};
static_assert(sizeof(AvaterData) == 0xac, "observed payload size");

extern NeNetworkManager* g_14157f0b0;

// Vtable 0x140f8bce0, singleton dat_141581968, secondary vtable 0x140f8bd58.
// Avatar updates are queued and sent on the next update; received ones are
// stored in the lobby character table.
class NeAvater : public INetworkBroadcast, public XG::Singleton<NeAvater> {
public:
    struct Entry {
        int m_target;  // -1: broadcast
        AvaterData m_data;
    };

    NeAvater();
    ~NeAvater() override {}

    void vf01() override {
        INetworkBroadcast::vf01();
        std::vector<Entry> empty;
        m_queue48.swap(empty);
    }
    void vf04(Job::HandlePrefix* job) override;
    int vf06(NetPacketBase* packet) override;
    int GetPacketType() override;

private:
    std::vector<Entry> m_queue48;  // +0x48
};

}}}
