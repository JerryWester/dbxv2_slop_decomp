#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketMobStatusReq : NetPacketBase : INetPacket.
// Fixed constructor advertises 8 payload bytes; nominal layout is unknown.
class CPacketMobStatusReq : public NetPacketBase {
public:
    CPacketMobStatusReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStatusReq(const void* data);
    ~CPacketMobStatusReq() override;
    static CPacketMobStatusReq* Create(const void* data, int size);
};
static_assert(sizeof(CPacketMobStatusReq) == 0x18, "observed factory allocation");

}}}
