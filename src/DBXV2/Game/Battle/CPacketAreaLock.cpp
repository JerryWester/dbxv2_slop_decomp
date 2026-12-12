#include "Game/Battle/NeAreaLock.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketAreaLock::CPacketAreaLock(const AreaLockData* data) : NetPacketBase(data, sizeof(AreaLockData)) {
}

// The retail deleting destructor 0x140203da0 inlines this body while vf04 calls the
// out-of-line copy 0x140203d90; one unit at /Ob1 cannot give both. Inline is kept
// because the deleting destructor was exact first (see issue #806).
CPacketAreaLock::~CPacketAreaLock() {
}

CPacketAreaLock* CPacketAreaLock::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAreaLock(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
