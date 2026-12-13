#include "Game/Battle/CPacketAvater.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketAvater::CPacketAvater(const AvaterData* data) : NetPacketBase(data, 0xac) {
}

CPacketAvater::~CPacketAvater() {
}

CPacketAvater* CPacketAvater::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAvater(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
