#pragma once
#include "Game/MatchingLobby/INetPacket.h"

namespace XG { namespace Game { namespace MatchingLobby {

// RTTI-backed two-slot interface. vf01 is a descriptive placeholder name;
// the shared implementation passes data/size to a registered packet factory.
class INetPacketFactory {
public:
    virtual ~INetPacketFactory();
    virtual INetPacket* vf01(const void* data, int size) = 0;
};

}}}
