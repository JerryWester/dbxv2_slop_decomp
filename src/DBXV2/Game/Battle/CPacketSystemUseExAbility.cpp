#include "Game/Battle/NeSystemUseExAbility.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemUseExAbility::CPacketSystemUseExAbility(const SystemUseExAbilityData* data)
    : NetPacketBase(data, sizeof(SystemUseExAbilityData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketSystemUseExAbility::~CPacketSystemUseExAbility() {
}

CPacketSystemUseExAbility* CPacketSystemUseExAbility::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemUseExAbility(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
