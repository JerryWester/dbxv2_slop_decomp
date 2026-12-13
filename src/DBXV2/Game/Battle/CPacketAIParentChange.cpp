#include "Game/Battle/CPacketAIParentChange.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketAIParentChange::CPacketAIParentChange(const AIParentChangeData* data) : NetPacketBase(data, 0x18) {
}

CPacketAIParentChange::~CPacketAIParentChange() {
}

CPacketAIParentChange* CPacketAIParentChange::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAIParentChange(data, size);
}

CPacketAIParentChangeResult::CPacketAIParentChangeResult(const AIParentChangeResultData* data) : NetPacketBase(data, 0x14) {
}

CPacketAIParentChangeResult::~CPacketAIParentChangeResult() {
}

CPacketAIParentChangeResult* CPacketAIParentChangeResult::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAIParentChangeResult(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
