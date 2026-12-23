#include "XG/Heap.h"
#include "Game/Event/DArtBook.h"
#include "Game/Common/FrameTiming.h"

// The target keeps this standard-library member as a separate instantiation.
extern template void std::vector<XG::SingletonObjBase*>::_Tidy();  // 0x14003e8b0

namespace XG {

template class SingletonObj<Game::Menu::MenuDArtSound>;

namespace Game {
namespace Event {

// View of the object that shows system screens; the art book asks whether one
// is open. GUESS: names.
class SystemScreen {
public:
    virtual ~SystemScreen();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual int IsOpen();  // [5]
};
SystemScreen* sub_1402d6fc0();

IPhase* DArtBook::Create(int mode) {
    return XG_NEW DArtBook();
}

int DArtBook::GetNextPhase() {
    return m_next_phase < 0 ? 4 : m_next_phase;
}

// The game must not be reset while a system screen is open.
void DArtBook::Update() {
    (this->*m_state)();
    if (Menu::MenuDArtSound* sound = Menu::MenuDArtSound::GetInstancePtr()) sound->Update(Common::GetFrameDelta());
    if (m_reset_locked != 0) {
        if (!sub_1402d6fc0()->IsOpen()) {
            Common::System::ResetManager::GetInstance()->SetPermission(1);
            m_reset_locked = 0;
        }
    } else {
        if (sub_1402d6fc0()->IsOpen()) {
            Common::System::ResetManager::GetInstance()->SetPermission(0);
            m_reset_locked = 1;
        }
    }
}

}  // namespace Event
}  // namespace Game
}  // namespace XG
