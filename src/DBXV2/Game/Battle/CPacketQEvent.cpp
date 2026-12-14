#include "Game/Battle/CPacketQEvent.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketQEvent::CPacketQEvent(const QEventData* data) : NetPacketBase(data, 0x14) {
}

CPacketQEvent::~CPacketQEvent() {
}

CPacketQEvent* CPacketQEvent::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQEvent(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
