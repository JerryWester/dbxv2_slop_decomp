#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketProfileRequest : NetPacketBase : INetPacket.
// Fixed constructor advertises 12 payload bytes; nominal layout is unknown.
class CPacketProfileRequest : public NetPacketBase {
public:
    CPacketProfileRequest(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketProfileRequest(const void* data);
    ~CPacketProfileRequest() override;
    static CPacketProfileRequest* Create(const void* data, int size);
};
static_assert(sizeof(CPacketProfileRequest) == 0x18, "observed factory allocation");

}}}
