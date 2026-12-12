#include "Game/Battle/NeGbbMsObjectBreakSync.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbMsObjectBreakSync::CPacketGbbMsObjectBreakSync(const GbbMsObjectBreakSyncData* data)
    : NetPacketBase(data, sizeof(GbbMsObjectBreakSyncData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#904).
CPacketGbbMsObjectBreakSync::~CPacketGbbMsObjectBreakSync() {
}

CPacketGbbMsObjectBreakSync* CPacketGbbMsObjectBreakSync::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsObjectBreakSync(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
