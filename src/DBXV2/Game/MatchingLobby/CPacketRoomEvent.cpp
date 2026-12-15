#include "Game/MatchingLobby/CPacketRoomEvent.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketRoomEvent::CPacketRoomEvent(const void* data)
    : NetPacketBase(data, 352) {}

CPacketRoomEvent::~CPacketRoomEvent() {}

CPacketRoomEvent* CPacketRoomEvent::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketRoomEvent(data, size);
}

}}}
