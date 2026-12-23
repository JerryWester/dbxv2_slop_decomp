#include "Game/Quest/EventRuntimeData.h"
#include "Game/Quest/QuestScriptSystem.h"

namespace XG {
namespace Game {
namespace Quest {

void QuestScriptSet::Update(float frames) {
    const QuestScriptSystem* quest = g_1415681b8;
    for (int i = 0; i < quest->m_scriptCountbc; ++i) {
        m_scripts20[i].Update(frames);
    }
}

void QuestScriptSet::Start() {
    const QuestScriptSystem* quest = g_1415681b8;
    for (int i = 0; i < quest->m_scriptCountbc; ++i) {
        m_scripts20[i].Start();
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
