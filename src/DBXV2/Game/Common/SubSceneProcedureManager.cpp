#include "XG/Heap.h"
#include "Game/Common/SubSceneProcedureManager.h"

namespace XG {
namespace Game {
namespace Common {

SubSceneProcedureManager::SubSceneProcedureManager() {
    for (int i = 0; i < PROCEDURE_NUM; ++i) {
        m_entries[i].procedure = nullptr;
        m_entries[i].index = 0;
    }
}

SubSceneProcedureManager::Procedure SubSceneProcedureManager::Get(int index) const {
    return m_entries[index].procedure;
}

void SubSceneProcedureManager::Clear() {
    for (int i = 0; i < PROCEDURE_NUM; ++i) {
        m_entries[i].procedure = nullptr;
        m_entries[i].index = 0;
    }
}

void SubSceneProcedureManager::Set(int index, Procedure procedure) {
    m_entries[index].procedure = procedure;
    m_entries[index].index = index;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
