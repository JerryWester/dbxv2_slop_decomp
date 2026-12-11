#include "Game/Menu/EditChara.h"

namespace XG {
namespace Game {
namespace Menu {

EditChara::~EditChara() {
    if (m_obj6b8 != nullptr) { delete m_obj6b8; m_obj6b8 = nullptr; }
    if (m_obj6c0 != nullptr) { delete m_obj6c0; m_obj6c0 = nullptr; }
    if (m_obj6c8 != nullptr) { delete m_obj6c8; m_obj6c8 = nullptr; }
    if (m_obj6d0 != nullptr) { delete m_obj6d0; m_obj6d0 = nullptr; }
    if (m_obj6d8 != nullptr) { delete m_obj6d8; m_obj6d8 = nullptr; }
    if (m_obj6e0 != nullptr) { delete m_obj6e0; m_obj6e0 = nullptr; }
    if (m_obj6e8 != nullptr) { delete m_obj6e8; m_obj6e8 = nullptr; }
    if (m_sub718 != nullptr) { delete m_sub718; m_sub718 = nullptr; }
    if (m_obj6f0 != nullptr) { delete m_obj6f0; m_obj6f0 = nullptr; }
    if (m_objb70 != nullptr) { delete m_objb70; m_objb70 = nullptr; }
    if (m_char_files_ptr != nullptr) {
        delete m_char_files_ptr;
        m_char_files_ptr = nullptr;
    }

    Func66DBD0();
    Func4FDED0();

    sub_140363bf0(m_snd708);
    m_snd708 = nullptr;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
