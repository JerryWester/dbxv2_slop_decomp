#include "XG/Heap.h"
#include "Game/Quest/QuestAutoTalk.h"

namespace XG {
namespace Game {
namespace Quest {

void sub_140819910();

QuestAutoTalk::QuestAutoTalk()
    : m_vec08(30),
      m_vec20(30),
      m_unk58(-1),
      m_monitor(0) {
    m_funcs[0] = &QuestAutoTalk::stateFunc0;
    m_funcs[1] = &QuestAutoTalk::stateFunc1;
    m_funcs[2] = &QuestAutoTalk::stateFunc2;
    m_funcs[3] = &QuestAutoTalk::stateFunc3;
}

QuestAutoTalk::~QuestAutoTalk() {
    m_vec20.clear();
    sub_140819910();
    std::vector<Entry52>().swap(m_vec08);
    std::vector<Entry20>().swap(m_vec20);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
