#include "Game/Battle/NeHit.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketHit::CPacketHit(const HitData* data) : NetPacketBase(data, sizeof(HitData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketHit::~CPacketHit() {
}

CPacketHit* CPacketHit::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketHit(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
