#include "Game/Battle/NeSystemCamera.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemCamera::CPacketSystemCamera(const SystemCameraData* data)
    : NetPacketBase(data, sizeof(SystemCameraData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#920).
CPacketSystemCamera::~CPacketSystemCamera() {
}

CPacketSystemCamera* CPacketSystemCamera::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemCamera(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
