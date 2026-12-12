#include "Game/Battle/NeGbbAreaChangeApproval.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbAreaChangeApproval::CPacketGbbAreaChangeApproval(const GbbAreaChangeApprovalData* data)
    : NetPacketBase(data, sizeof(GbbAreaChangeApprovalData)) {
}

// Request calls this out of line; the packet TU inlines it into its deleting
// wrapper with /Ob2 (#806/#867).
CPacketGbbAreaChangeApproval::~CPacketGbbAreaChangeApproval() {
}

CPacketGbbAreaChangeApproval* CPacketGbbAreaChangeApproval::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbAreaChangeApproval(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
