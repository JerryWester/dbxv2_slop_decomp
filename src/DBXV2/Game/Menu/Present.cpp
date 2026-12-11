#include "Game/Menu/Present.h"

namespace XG {
namespace Game {
namespace Menu {

Present::~Present() {
    PresentLock();
    g_present_mgr_d110->m_list72f0.Remove(static_cast<PresentListener2*>(this));
    PresentUnlock();

    vf03();

    PresentLock();
    g_present_mgr_d110->m_list7620.Remove(static_cast<PresentListener1*>(this));
    PresentUnlock();

    Func66DBD0();
    Func2C7810();

    if (m_obj220 != nullptr) {
        delete m_obj220;
        m_obj220 = nullptr;
    }
    if (m_obj228 != nullptr) {
        delete m_obj228;
        m_obj228 = nullptr;
    }
    if (m_obj218 != nullptr) {
        delete m_obj218;
        m_obj218 = nullptr;
    }
    if (m_obj230 != nullptr) {
        delete m_obj230;
        m_obj230 = nullptr;
    }
    if (m_sub238 != nullptr) {
        delete m_sub238;
        m_sub238 = nullptr;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
