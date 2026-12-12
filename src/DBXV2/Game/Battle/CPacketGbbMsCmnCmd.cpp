#include "Game/Battle/NeGbbMsCommonCommand.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbMsCmnCmd::CPacketGbbMsCmnCmd(const GbbMsCommonCommandData* data)
    : NetPacketBase(data, sizeof(GbbMsCommonCommandData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#901).
CPacketGbbMsCmnCmd::~CPacketGbbMsCmnCmd() {
}

CPacketGbbMsCmnCmd* CPacketGbbMsCmnCmd::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsCmnCmd(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
