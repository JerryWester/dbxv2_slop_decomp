#pragma once
#include "Game/MatchingLobby/INetPacketFactory.h"
#include "Game/MatchingLobby/CMap.h"
#include "XG/RingQueue.h"
#include "render_pass_x64/XG/SingletonObj.h"
#include <vector>

namespace XG { namespace Game { namespace MatchingLobby {

// Descriptive holder name. The constructor's 24-byte vector reserves 32;
// its external cleanup is the shared sub_140152a00. Full owner API unknown.
struct NetworkEventOwners {
    explicit NetworkEventOwners(std::size_t capacity) { m_items.reserve(capacity); }
    ~NetworkEventOwners();
    std::vector<XG::SingletonObjBase*> m_items;
};

struct PacketFactoryEntry {
    typedef INetPacket* (*CreateFunction)(const void*, int);
    CreateFunction create;
    int type;
    int subtype;
};

class NetworkEventBuilder : public Lobby::CSingleton<NetworkEventBuilder>,
                            public INetPacketFactory {
public:
    NetworkEventBuilder();
    virtual ~NetworkEventBuilder();

    // Native shared fold at 0x140205060, probably owned by Battle's builder.
    // Declaration only: do not duplicate that implementation in this TU.
    INetPacket* vf01(const void* data, int size) override;
    void Func4643E0();  // registration/setup, external 0x1404643e0

private:
    NetworkEventOwners m_events10;
    XG::RingQueue<PacketFactoryEntry> m_factories28;
};

static_assert(sizeof(NetworkEventOwners) == 0x18, "event-owner vector layout");
static_assert(sizeof(PacketFactoryEntry) == 0x10, "packet factory entry layout");
static_assert(sizeof(XG::RingQueue<PacketFactoryEntry>) == 0x48, "factory queue layout");
static_assert(sizeof(NetworkEventBuilder) == 0x70, "builder allocation layout");

}}}
