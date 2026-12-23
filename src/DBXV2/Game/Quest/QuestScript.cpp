#include "Game/Quest/EventRuntimeData.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

void QuestScript::Start() {
    if (m_runtime48) {
        delete m_runtime48;
        m_runtime48 = nullptr;
    }
    m_runtime48 = new (nullptr, -1, nullptr) EventRuntimeData();
    if (m_runtime48) {
        m_runtime48->Load(m_file10);
    }
}

void QuestScript::Update(float frames) {
    if (m_runtime48) {
        m_runtime48->ChangeState(m_state00, m_restart04, m_value08);
        m_runtime48->Update(this);
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
