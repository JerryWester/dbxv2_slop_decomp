#include "Game/Menu/Main.h"

namespace std {
extern template void vector<XG::Game::Menu::MenuSub5B0*>::_Tidy();
}

namespace XG {
namespace Game {
namespace Menu {

Main::~Main() {
    if (m_sub5e0 != nullptr) {
        delete m_sub5e0;
        m_sub5e0 = nullptr;
    }

    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }

    if (m_obj5e8 != nullptr) {
        m_obj5e8->Finalize();
    }
    m_unk2c = 0;
    if (m_obj5e8 != nullptr) {
        delete m_obj5e8;
        m_obj5e8 = nullptr;
    }

    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr) {
            delete m_vec5b0[i];
            m_vec5b0[i] = nullptr;
        }
    }
    m_vec5b0.clear();

    CleanupBootAndCamera();

    if (m_ref660 != nullptr) {
        m_ref660->Release();
    }
    m_ref660 = nullptr;

    if (m_ref658 != nullptr) {
        m_ref658->Release();
    }
    m_ref658 = nullptr;

    Battle::ReleaseCharacterFiles(&m_chara_files638);

    if (m_sub630 != nullptr) {
        delete m_sub630;
        m_sub630 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
