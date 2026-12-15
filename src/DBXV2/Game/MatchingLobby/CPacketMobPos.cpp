#include "Game/MatchingLobby/CPacketMobPos.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketMobPos::CPacketMobPos(const void* data)
    : NetPacketBase(data, 0x24) {}

CPacketMobPos::~CPacketMobPos() {}

CPacketMobPos* CPacketMobPos::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketMobPos(data, size);
}

}}}
