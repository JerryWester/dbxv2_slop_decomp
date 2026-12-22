#include "Game/Event/Title.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Event {

IPhase* Title::Create(int mode) {
    return XG_NEW Title(mode);
}

void Title::Finish() {
    m_finished = 1;
    if (m_menu != nullptr) {
        delete m_menu;
        m_menu = nullptr;
    }
    Sound::StopBankType(1, 0);
    if (m_reset_locked) {
        Common::System::ResetManager::GetInstance()->SetPermission(1);
        m_reset_locked = 0;
    }
}

int Title::GetNextPhase() {
    return m_next_phase < 0 ? 1 : m_next_phase;
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
