#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI: CPacketMobStatusRecv : NetPacketBase : INetPacket.
// Fixed constructor advertises 352 payload bytes; nominal layout is unknown.
class CPacketMobStatusRecv : public NetPacketBase {
public:
    CPacketMobStatusRecv(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketMobStatusRecv(const void* data);
    ~CPacketMobStatusRecv() override;
    // Own return-one validator, folded at 0x14001fa10.
    int vf01() override;
    static CPacketMobStatusRecv* Create(const void* data, int size);
};
static_assert(sizeof(CPacketMobStatusRecv) == 0x18, "observed factory allocation");

}}}
