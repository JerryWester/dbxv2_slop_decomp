#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketMobPos : NetPacketBase : INetPacket.
// Fixed constructor advertises 36 payload bytes; nominal layout is unknown.
class CPacketMobPos : public NetPacketBase {
public:
    CPacketMobPos(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobPos(const void* data);
    ~CPacketMobPos() override;
    static CPacketMobPos* Create(const void* data, int size);
};
static_assert(sizeof(CPacketMobPos) == 0x18, "observed factory allocation");

}}}
