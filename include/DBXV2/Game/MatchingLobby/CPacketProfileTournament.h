#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketProfileTournament : NetPacketBase : INetPacket.
// Fixed constructor advertises 256 payload bytes; nominal layout is unknown.
class CPacketProfileTournament : public NetPacketBase {
public:
    CPacketProfileTournament(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketProfileTournament(const void* data);
    ~CPacketProfileTournament() override;
    static CPacketProfileTournament* Create(const void* data, int size);
};
static_assert(sizeof(CPacketProfileTournament) == 0x18, "observed factory allocation");

}}}
