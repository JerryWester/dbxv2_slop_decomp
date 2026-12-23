#include "Game/Quest/EventRuntimeData.h"

// Members that the game calls at their shared out-of-line copies.
namespace std {
extern template basic_string<char>& basic_string<char>::assign(const char*, size_t);  // 0x140041b20
}

namespace XG {
namespace Game {
namespace Quest {

void EventCommandWork::SetRandom(EventRandom* random) {
    for (int i = 0; i < 5; ++i) {
        m_random[i] = random->m_current->GetInt();
    }
}

void EventVars::Clear() {
    m_text = "";
    m_unk160 = 0;
    for (int i = 0; i < 10; ++i) {
        m_texts[i] = "";
    }
}

void EventCommandWork::Clear() {
    m_values[0] = 0;
    m_values[1] = 0;
    m_values[2] = 0;
}

void EventWork::Clear() {
    m_unk00 = 0;
    for (int i = 0; i < 7; ++i) {
        m_values04[i] = -1;
    }
    m_unk20 = 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
