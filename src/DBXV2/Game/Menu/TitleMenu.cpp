#include "Game/Menu/TitleMenu.h"

extern template void std::list<XG::Game::Menu::TitleSub3A0Elem>::clear() noexcept;

namespace XG {
namespace Game {
namespace Menu {

TitleMenu::~TitleMenu() {
    if (m_obj250 != nullptr) {
        delete m_obj250;
        m_obj250 = nullptr;
    }
    if (m_obj230 != nullptr) {
        delete m_obj230;
        m_obj230 = nullptr;
    }
    if (m_obj258 != nullptr) {
        delete m_obj258;
        m_obj258 = nullptr;
    }
    if (m_obj260 != nullptr) {
        delete m_obj260;
        m_obj260 = nullptr;
    }

    TitleFunc775F70();
    TitleFunc782740();
    Func66DDD0();

    Battle::ReleaseCharacterFiles(&m_char_files);

    TitleReleaseMsgFile(&m_msg_files[3]);
    TitleReleaseMsgFile(&m_msg_files[2]);
    TitleReleaseMsgFile(&m_msg_files[1]);
    TitleReleaseMsgFile(&m_msg_files[0]);

    if (m_obj480 != nullptr) {
        delete m_obj480;
        m_obj480 = nullptr;
    }
    if (m_obj4a0 != nullptr) {
        delete m_obj4a0;
        m_obj4a0 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
