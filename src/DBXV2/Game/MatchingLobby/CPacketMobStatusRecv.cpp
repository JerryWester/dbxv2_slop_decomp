#include "Game/MatchingLobby/CPacketMobStatusRecv.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketMobStatusRecv::CPacketMobStatusRecv(const void* data)
    : NetPacketBase(data, 0x160) {}

CPacketMobStatusRecv::~CPacketMobStatusRecv() {}

CPacketMobStatusRecv* CPacketMobStatusRecv::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketMobStatusRecv(data, size);
}

}}}
