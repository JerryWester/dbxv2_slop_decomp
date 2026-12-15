#include "Game/MatchingLobby/CPacketProfileRequest.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketProfileRequest::CPacketProfileRequest(const void* data)
    : NetPacketBase(data, 12) {}

CPacketProfileRequest::~CPacketProfileRequest() {}

CPacketProfileRequest* CPacketProfileRequest::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketProfileRequest(data, size);
}

}}}
