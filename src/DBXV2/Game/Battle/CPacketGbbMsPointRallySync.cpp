#include "Game/Battle/NeGbbMsPointRallySync.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbMsPointRallySync::CPacketGbbMsPointRallySync(const GbbMsPointRallySyncData* data)
    : NetPacketBase(data, sizeof(GbbMsPointRallySyncData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#905).
CPacketGbbMsPointRallySync::~CPacketGbbMsPointRallySync() {
}

CPacketGbbMsPointRallySync* CPacketGbbMsPointRallySync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsPointRallySync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
