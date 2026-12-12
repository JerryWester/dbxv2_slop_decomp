#include "Game/Battle/NeGbbMissionPoint.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbMissionPoint::CPacketGbbMissionPoint(const GbbMissionPointData* data)
    : NetPacketBase(data, sizeof(GbbMissionPointData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#900).
CPacketGbbMissionPoint::~CPacketGbbMissionPoint() {
}

CPacketGbbMissionPoint* CPacketGbbMissionPoint::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMissionPoint(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
