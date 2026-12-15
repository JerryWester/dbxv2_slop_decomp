#include "Game/MatchingLobby/CPacketProfileRecord.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace MatchingLobby {

CPacketProfileRecord::CPacketProfileRecord(const void* data)
    : NetPacketBase(data, 472) {}

CPacketProfileRecord::~CPacketProfileRecord() {}

CPacketProfileRecord* CPacketProfileRecord::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketProfileRecord(data, size);
}

}}}
