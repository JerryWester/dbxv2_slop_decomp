#include "Game/Battle/CPacketSystemCombiNoticeSE.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemCombiNoticeSE* CPacketSystemCombiNoticeSE::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemCombiNoticeSE(data, size);
}

}}}
