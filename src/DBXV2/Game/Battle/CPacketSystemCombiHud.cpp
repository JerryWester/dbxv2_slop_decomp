#include "Game/Battle/CPacketSystemCombiHud.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemCombiHud::CPacketSystemCombiHud(const void* data)
    : NetPacketBase(data, 0x1c) {}

CPacketSystemCombiHud::~CPacketSystemCombiHud() {}

CPacketSystemCombiHud* CPacketSystemCombiHud::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemCombiHud(data, size);
}

}}}
