#include "Game/Menu/StaffRoll_FS.h"

namespace XG {
namespace Game {
namespace Menu {

StaffRoll_FS::~StaffRoll_FS() {
    g_room_sys_81f0->Func364350(0x289);
    m_sampler.Finalize();
    m_listener_list.Clear();
    Battle::ReleaseCharacterFiles(&m_chara_files);

    if (m_ref1928 != nullptr) {
        m_ref1928->Release();
        m_ref1928 = nullptr;
    }
    if (m_obj1930 != nullptr) {
        delete m_obj1930;
        m_obj1930 = nullptr;
    }
    if (m_obj1b58 != nullptr) {
        delete m_obj1b58;
        m_obj1b58 = nullptr;
    }
    if (m_ref1b60 != nullptr) {
        m_ref1b60->Release();
        m_ref1b60 = nullptr;
    }
    if (m_ref1b68 != nullptr) {
        m_ref1b68->Release();
        m_ref1b68 = nullptr;
    }
    if (m_obj1b70 != nullptr) {
        delete m_obj1b70;
        m_obj1b70 = nullptr;
    }
    if (m_ref1b78 != nullptr) {
        m_ref1b78->Release();
        m_ref1b78 = nullptr;
    }
    if (m_ref1b80 != nullptr) {
        m_ref1b80->Release();
        m_ref1b80 = nullptr;
    }

    m_sub1960.Func2CCD60();
    m_sub1960.Func2CB4B0();
    GetStaffGlobal2CC2D0()->Func2CC1A0(1, 1);
    StaffCleanup364060(1, 0);
    StaffCleanup364060(0x289, 0);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
