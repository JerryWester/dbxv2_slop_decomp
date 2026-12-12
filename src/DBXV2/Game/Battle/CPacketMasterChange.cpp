#include "Game/Battle/NeMasterChange.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMasterChange::CPacketMasterChange(const MasterChangeData* data)
    : NetPacketBase(data, sizeof(MasterChangeData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#907).
CPacketMasterChange::~CPacketMasterChange() {
}

CPacketMasterChange* CPacketMasterChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterChange(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
