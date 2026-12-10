#include "Game/Menu/RoomControl.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Menu {

RoomControl::~RoomControl() {
    m_listener_list.Clear();
    std::memset(m_unk_a18, 0, sizeof(m_unk_a18));

    if (m_flag9c0 != 0) {
        m_unk9c4[0] = 0;
        m_unk9c4[1] = 0;
        m_unk9c4[2] = 0;
        if (m_obj788 != nullptr) {
            m_obj788->Func56490(0, 0, 0);
        }
        m_flag9c0 = 0;
    }

    Finalize();

    if (m_obj958 != nullptr) {
        delete m_obj958;
        m_obj958 = nullptr;
    }

    g_room_menu_main->Func668700();

    if (m_obj9d0 != nullptr) {
        delete m_obj9d0;
        m_obj9d0 = nullptr;
    }

    m_unk9d8 = nullptr;
    m_unk9e0 = nullptr;
    m_unk9e8 = 1;
    m_unk9ec = 1;

    if (m_unk_a08 != nullptr) {
        sub_140363bf0(m_unk_a08);
        m_unk_a08 = nullptr;
    }

    if (m_flag_a00 != 0) {
        g_room_sys_81f0->Func364350(0x20);
        m_flag_a00 = 0;
    }

    if (m_obj780 != nullptr) {
        delete m_obj780;
        m_obj780 = nullptr;
    }
    if (m_obj788 != nullptr) {
        delete m_obj788;
        m_obj788 = nullptr;
    }
    if (m_obj9f0 != nullptr) {
        delete m_obj9f0;
        m_obj9f0 = nullptr;
    }
    if (m_obj9f8 != nullptr) {
        delete m_obj9f8;
        m_obj9f8 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
