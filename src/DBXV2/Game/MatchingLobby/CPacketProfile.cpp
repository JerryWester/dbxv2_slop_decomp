#include "Game/MatchingLobby/CPacketProfile.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketProfile::CPacketProfile(const void* data)
    : NetPacketBase(data, 288) {}

CPacketProfile::~CPacketProfile() {}

CPacketProfile* CPacketProfile::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketProfile(data, size);
}

}}}
