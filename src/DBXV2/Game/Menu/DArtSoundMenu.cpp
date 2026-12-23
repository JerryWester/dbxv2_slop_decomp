#include "XG/Heap.h"
#include "Game/Menu/DArtSoundMenu.h"
#include "Game/Event/DArtBook.h"
#include "Game/Menu/DArtOptionUI.h"

namespace XG { namespace Game {
namespace Common {
namespace Procedure {

// Runs the current state; the first update of a state starts at step 0.
template <class T>
void Single<T>::vf01() {
    if (m_state_set40 != 0) {
        SetStep(0);
        m_state_set40 = 0;
    }
    if (m_state28 != nullptr) (static_cast<T*>(this)->*m_state28)();
}

}  // namespace Procedure
}  // namespace Common

namespace Menu {

DArtSoundMenu::DArtSoundMenu() : OggyBaseSe(0, 0), m_is_finished238(0), m_track23c(-1), m_option240(nullptr) {
    m_option240 = XG_NEW DArtOptionUI();
    SetState(&DArtSoundMenu::StateOpen);
}

DArtSoundMenu::~DArtSoundMenu() {
    if (m_option240 != nullptr) {
        delete m_option240;
        m_option240 = nullptr;
    }
}

void DArtSoundMenu::vf09(float elapsed) {
    SingleBase::Update();
    if (m_option240 != nullptr) {
        m_option240->vf09(elapsed);
    }
}

void DArtSoundMenu::vf11(Eva::EmDrawContext* context) {
    if (m_option240 != nullptr) {
        m_option240->vf11(context);
    }
}

void DArtSoundMenu::StateStart() {
    if (m_option240->IsStarted()) {
        m_option240->vf18(1);
        SetState(&DArtSoundMenu::StateSelect);
    }
}

void DArtSoundMenu::StateClose() {
    if (m_option240 != nullptr) {
        delete m_option240;
        m_option240 = nullptr;
    }
    OggyBase::vf12();
    if (m_track23c >= 0) {
        m_track23c = -1;
        MenuDArtSound::GetInstancePtr()->sub_1404dbbf0();
    }
    m_is_finished238 = 1;
    SetState(&DArtSoundMenu::StateDone);
}

void DArtSoundMenu::StateDone() {}

void DArtSoundMenu::SetGuide(int track) {
    MenuDArtSound::GetInstancePtr()->sub_1403d0e40();  // the game does not use this result
    int guide;
    if (track < 0) {
        guide = 0;
    } else {
        const int is_other = MenuDArtSound::GetInstancePtr()->sub_1403d0e40()[track]->IsOther();
        guide = is_other ? 0xe0 : 0x82;
    }
    m_option240->SetGuide(guide, 0, 0);
}
}  // namespace Menu
}}  // namespace XG::Game
