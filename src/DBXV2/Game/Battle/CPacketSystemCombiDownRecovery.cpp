#include "Game/Battle/CPacketSystemCombiDownRecovery.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemCombiDownRecovery::CPacketSystemCombiDownRecovery(const void* data)
    : NetPacketBase(data, 0x10) {}

CPacketSystemCombiDownRecovery::~CPacketSystemCombiDownRecovery() {}

CPacketSystemCombiDownRecovery* CPacketSystemCombiDownRecovery::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemCombiDownRecovery(data, size);
}

}}}
