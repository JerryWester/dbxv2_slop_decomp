#include "Game/Menu/TtlMenuFigureSelect.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Menu {

TtlMenuFigureSelect::~TtlMenuFigureSelect() {
    if (g_ttl_fig_sys_81d0->Func668CC0() != nullptr) {
        g_ttl_fig_sys_81d0->Func668CC0()->Func6970E0();
    }

    if (m_flag218 == 0 && m_obj210 != nullptr) { delete m_obj210; m_obj210 = nullptr; }
    if (m_flag228 == 0 && m_obj220 != nullptr) { delete m_obj220; m_obj220 = nullptr; }
    if (m_flag238 == 0 && m_obj230 != nullptr) { delete m_obj230; m_obj230 = nullptr; }
    if (m_obj260 != nullptr) { delete m_obj260; m_obj260 = nullptr; }

    if (m_unk2d8 != 2) {
        TtlFigReleaseFes(m_fes2c8);
        if (m_fes2c8 != nullptr) { delete m_fes2c8; m_fes2c8 = nullptr; }
    }

    if (m_obj240 != nullptr) { delete m_obj240; m_obj240 = nullptr; }
    if (m_sub2e0 != nullptr) { delete m_sub2e0; m_sub2e0 = nullptr; }
    if (m_obj270 != nullptr) { delete m_obj270; m_obj270 = nullptr; }
    if (m_obj278 != nullptr) { delete m_obj278; m_obj278 = nullptr; }
    if (m_sub330 != nullptr) { delete m_sub330; m_sub330 = nullptr; }
    if (m_obj280 != nullptr) { delete m_obj280; m_obj280 = nullptr; }
    if (m_obj250 != nullptr) { delete m_obj250; m_obj250 = nullptr; }
    if (m_obj258 != nullptr) { delete m_obj258; m_obj258 = nullptr; }
    if (m_obj268 != nullptr) { delete m_obj268; m_obj268 = nullptr; }
    if (m_obj2c0 != nullptr) { delete m_obj2c0; m_obj2c0 = nullptr; }
    if (m_obj288 != nullptr) { delete m_obj288; m_obj288 = nullptr; }
    if (m_obj248 != nullptr) { delete m_obj248; m_obj248 = nullptr; }

    Common::OggyBase::vf04();
    std::memset(&m_unk1f0, 0, 8);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
