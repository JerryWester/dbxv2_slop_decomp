#include "Game/Battle/NeGbbMsCommonSyncReply.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbMsCommonSyncReply::CPacketGbbMsCommonSyncReply(const GbbMsCommonSyncReplyData* data)
    : NetPacketBase(data, sizeof(GbbMsCommonSyncReplyData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#903).
CPacketGbbMsCommonSyncReply::~CPacketGbbMsCommonSyncReply() {
}

CPacketGbbMsCommonSyncReply* CPacketGbbMsCommonSyncReply::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsCommonSyncReply(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
