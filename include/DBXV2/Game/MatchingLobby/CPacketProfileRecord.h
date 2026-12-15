#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketProfileRecord : NetPacketBase : INetPacket.
// Fixed constructor advertises 472 payload bytes; nominal layout is unknown.
class CPacketProfileRecord : public NetPacketBase {
public:
    CPacketProfileRecord(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketProfileRecord(const void* data);
    ~CPacketProfileRecord() override;
    static CPacketProfileRecord* Create(const void* data, int size);
};
static_assert(sizeof(CPacketProfileRecord) == 0x18, "observed factory allocation");

}}}
