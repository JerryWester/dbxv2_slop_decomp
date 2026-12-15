#include "Game/Battle/CPacketShot.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketShot::CPacketShot(const void* data)
    : NetPacketBase(data, 0x3c) {}

CPacketShot::~CPacketShot() {}

CPacketShot* CPacketShot::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketShot(data, size);
}

}}}
