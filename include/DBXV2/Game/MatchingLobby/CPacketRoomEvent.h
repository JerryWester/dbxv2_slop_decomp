#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketRoomEvent : NetPacketBase : INetPacket.
// Fixed constructor advertises 352 payload bytes; nominal layout is unknown.
class CPacketRoomEvent : public NetPacketBase {
public:
    CPacketRoomEvent(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketRoomEvent(const void* data);
    ~CPacketRoomEvent() override;
    static CPacketRoomEvent* Create(const void* data, int size);
};
static_assert(sizeof(CPacketRoomEvent) == 0x18, "observed factory allocation");

}}}
