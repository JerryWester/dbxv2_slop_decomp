#include "Game/Battle/NeGbbMsCommonDamage.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketGbbMsCmnDamage::CPacketGbbMsCmnDamage(const GbbMsCommonDamageData* data)
    : NetPacketBase(data, sizeof(GbbMsCommonDamageData)) {
}

// External in the event TU; inlined into the packet deleting wrapper with /Ob2 (#902).
CPacketGbbMsCmnDamage::~CPacketGbbMsCmnDamage() {
}

CPacketGbbMsCmnDamage* CPacketGbbMsCmnDamage::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsCmnDamage(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
