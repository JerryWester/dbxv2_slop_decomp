#include "Game/Battle/NeSystemUseAbility.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemUseAbility::CPacketSystemUseAbility(const SystemUseAbilityData* data)
    : NetPacketBase(data, sizeof(SystemUseAbilityData)) {
}

CPacketSystemUseAbilityResult::CPacketSystemUseAbilityResult(const SystemUseAbilityData* data)
    : NetPacketBase(data, sizeof(SystemUseAbilityData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketSystemUseAbility::~CPacketSystemUseAbility() {
}

CPacketSystemUseAbilityResult::~CPacketSystemUseAbilityResult() {
}

CPacketSystemUseAbility* CPacketSystemUseAbility::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemUseAbility(data, size);
}

CPacketSystemUseAbilityResult* CPacketSystemUseAbilityResult::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemUseAbilityResult(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
