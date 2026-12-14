#include "Game/Quest/ArchiveFlowScript.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

ArchiveFlowScript::ArchiveFlowScript() {}

const ArchiveFlowScriptRecord* ArchiveFlowScript::FindRecord(int id) {
    if (id < 0) {
        return nullptr;
    }
    int count = GetTableEntryCount(0);
    for (int i = 0; i < count; ++i) {
        const ArchiveFlowScriptRecord* record = static_cast<const ArchiveFlowScriptRecord*>(
            GetData2D(sizeof(ArchiveFlowScriptRecord), i, 0));
        if (record && id == record->m_id00) {
            return record;
        }
    }
    return nullptr;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
