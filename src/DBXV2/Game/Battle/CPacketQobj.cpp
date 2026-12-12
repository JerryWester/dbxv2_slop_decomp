#include "Game/Battle/NeQobj.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketQobj::CPacketQobj(const QobjData* data)
    : NetPacketBase(data, sizeof(QobjData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketQobj::~CPacketQobj() {
}

CPacketQobj* CPacketQobj::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketQobj(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
