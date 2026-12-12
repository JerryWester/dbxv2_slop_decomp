#include "Game/Battle/NeSystemFlag.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemFlag::CPacketSystemFlag(const SystemFlagData* data)
    : NetPacketBase(data, sizeof(SystemFlagData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#908).
CPacketSystemFlag::~CPacketSystemFlag() {
}

CPacketSystemFlag* CPacketSystemFlag::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemFlag(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
