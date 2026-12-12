#include "Game/Battle/NeSystemResultUniverseArtsFestival.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemResultUniverseArtsFestival::CPacketSystemResultUniverseArtsFestival(
    const SystemResultUniverseArtsFestivalData* data)
    : NetPacketBase(data, sizeof(SystemResultUniverseArtsFestivalData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#909).
CPacketSystemResultUniverseArtsFestival::~CPacketSystemResultUniverseArtsFestival() {
}

CPacketSystemResultUniverseArtsFestival* CPacketSystemResultUniverseArtsFestival::Create(
    const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResultUniverseArtsFestival(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
