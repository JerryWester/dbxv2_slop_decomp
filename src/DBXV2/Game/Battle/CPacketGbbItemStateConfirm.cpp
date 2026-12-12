#include "Game/Battle/NeGbbItemStateConfirm.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbItemStateConfirm::CPacketGbbItemStateConfirm(const GbbItemStateConfirmData* data)
    : NetPacketBase(data, sizeof(GbbItemStateConfirmData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#899).
CPacketGbbItemStateConfirm::~CPacketGbbItemStateConfirm() {
}

CPacketGbbItemStateConfirm* CPacketGbbItemStateConfirm::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbItemStateConfirm(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
