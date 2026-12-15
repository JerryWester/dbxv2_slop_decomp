#include "Game/Battle/CPacketSystemCombiNetDisconnectNtc.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemCombiNetDisconnectNtc* CPacketSystemCombiNetDisconnectNtc::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemCombiNetDisconnectNtc(data, size);
}

}}}
