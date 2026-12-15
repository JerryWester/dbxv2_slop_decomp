#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketProfile : NetPacketBase : INetPacket.
// Fixed constructor advertises 288 payload bytes; nominal layout is unknown.
class CPacketProfile : public NetPacketBase {
public:
    CPacketProfile(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketProfile(const void* data);
    ~CPacketProfile() override;
    static CPacketProfile* Create(const void* data, int size);
};
static_assert(sizeof(CPacketProfile) == 0x18, "observed factory allocation");

}}}
