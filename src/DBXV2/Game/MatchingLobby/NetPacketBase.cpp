#include "Game/MatchingLobby/INetPacket.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

INetPacket::~INetPacket() {}

NetPacketBase::NetPacketBase(const void* data, int size)
    : m_data08(data), m_size10(size) {}

NetPacketBase::~NetPacketBase() {}

int NetPacketBase::vf01() {
    const int type = static_cast<const unsigned char*>(m_data08)[0];
    if (GetType() != type) return 0;
    const int subtype = static_cast<const unsigned char*>(m_data08)[1];
    if (GetSubType() != subtype) return 0;
    if (static_cast<const signed char*>(m_data08)[2] < 0) return 0;
    return 1;
}

}}}
