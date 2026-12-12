#include "Game/Battle/NeGbbItemLayoutSync.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbItemLayoutSync::CPacketGbbItemLayoutSync(const GbbItemLayoutSyncData* data)
    : NetPacketBase(data, sizeof(GbbItemLayoutSyncData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#916).
CPacketGbbItemLayoutSync::~CPacketGbbItemLayoutSync() {
}

CPacketGbbItemLayoutSync* CPacketGbbItemLayoutSync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbItemLayoutSync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
