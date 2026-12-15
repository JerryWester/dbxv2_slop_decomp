#include "Game/Battle/CPacketShotCancel.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketShotCancel::CPacketShotCancel(const void* data)
    : NetPacketBase(data, 0x18) {}

CPacketShotCancel::~CPacketShotCancel() {}

}}}
