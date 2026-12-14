// XG::Game::Quest::QuestNpcCharaAnimObject
#include "Game/Quest/QuestNpcCharaAnimObject.h"

#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

QuestNpcCharaAnimObject::QuestNpcCharaAnimObject() : m_motione0(0) {}

void QuestNpcCharaAnimObject::SetMotionId(int motion) { m_motione0 = motion; }

void QuestNpcCharaAnimObject::vf03() {
    QuestNpcObject::vf03();
    if (m_modelc8) {
        m_modelc8->EndTalk();
        m_modelc8->SetMotion(5, m_motione0);
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
