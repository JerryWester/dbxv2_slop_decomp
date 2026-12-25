#pragma once
// Members that the game expands in EmObject::CalcHeapSize (0x180039040), its
// constructor and its destructor, for xgcore only. The classes still export them.
#include "Eva/EmNodeMapManager.h"
#include "Eva/EmObject.h"
#include "Eva/EmPlacement.h"

namespace XG {
namespace Eva {

// Header, base and inverse base matrices, then the local matrices (with the
// root at index -1), palette, model indices and material values.
inline unsigned long long EmObjectCompiled::CalcHeapSize(unsigned int nodes, unsigned int groups, unsigned int materials) {
    unsigned __int64 size = sizeof(EmObjectCompiled) + sizeof(EmMatrix) * 2;
    size += sizeof(EmMatrix) * ((unsigned __int64)(nodes + 1) + nodes);
    size += alignSize(sizeof(int) * groups);
    size += sizeof(EmMaterialValue) * materials;
    return (size + 0x7f) & ~0x7full;
}

inline void EmObjectCompiled::Uninstantiate() {
    if (use_heap) delete this;
}

inline unsigned long long EmNodeMapManager::CalcHeapSize(const EMO_NODE_HEAD* head) {
    const auto slot_size = (sizeof(EmNodeNameMap) + sizeof(int) * head->node_count + 15) & ~15ULL;
    return (slot_size + sizeof(EmNodeMapManager) / SlotCount) * SlotCount;
}

}  // namespace Eva
}  // namespace XG
