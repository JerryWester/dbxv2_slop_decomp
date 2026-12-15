#include "Game/MatchingLobby/CPacketProfileTournament.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketProfileTournament::CPacketProfileTournament(const void* data)
    : NetPacketBase(data, 256) {}

CPacketProfileTournament::~CPacketProfileTournament() {}

CPacketProfileTournament* CPacketProfileTournament::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketProfileTournament(data, size);
}

}}}
