#include "Game/MatchingLobby/CPacketMobStatusReq.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketMobStatusReq::CPacketMobStatusReq(const void* data)
    : NetPacketBase(data, 8) {}

CPacketMobStatusReq::~CPacketMobStatusReq() {}

CPacketMobStatusReq* CPacketMobStatusReq::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketMobStatusReq(data, size);
}

}}}
