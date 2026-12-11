#include "Game/Menu/TtlMenuFigureSelect.h"
#include <cstring>

namespace XG {
namespace Game {
namespace Menu {

int sub_14066d5a0(OggyBase* self);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);
void sub_1408bfc60(OggyBase* child);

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

void TtlMenuFigureSelect::vf09(float elapsed) {
    if ((this->*m_procs350[m_state1f8])(elapsed)) return;
    OggyBase::vf09(elapsed);
    if (Common::OggyUiPrefix* ui = m_ui40) sub_140698b90(sub_140698980(), ui, &m_value34c);
    if (m_flag218 == 0) m_obj210->vf09(elapsed);
    if (m_obj220 != nullptr && !sub_14066d5a0(m_obj220)) m_obj220->vf09(elapsed);
    if (m_obj280 != nullptr && !sub_14066d5a0(m_obj280)) m_obj280->vf09(elapsed);
    if (m_obj268 != nullptr) m_obj268->vf09(elapsed);
    if (m_flag238 == 0 && m_obj230 != nullptr && !sub_14066d5a0(m_obj230)) m_obj230->vf09(elapsed);
    if (m_obj260 != nullptr) m_obj260->vf09(elapsed);
    if (m_obj240 != nullptr) m_obj240->vf09(elapsed);
    if (m_obj298 != nullptr) m_obj298->vf09(elapsed);
    if (m_obj248 != nullptr) m_obj248->vf09(elapsed);
    if (m_obj278 != nullptr) m_obj278->vf09(elapsed);
    if (m_obj270 != nullptr) m_obj270->vf09(elapsed);
    if (m_obj288 != nullptr) m_obj288->vf09(elapsed);
    if (m_obj250 != nullptr) {
        if (sub_14066d5a0(m_obj250)) {
            if (m_obj250 != nullptr) {
                delete m_obj250;
                m_obj250 = nullptr;
            }
        } else {
            m_obj250->vf09(elapsed);
        }
    }
    if (m_obj258 != nullptr) {
        if (sub_14066d5a0(m_obj258)) {
            if (m_obj258 != nullptr) {
                delete m_obj258;
                m_obj258 = nullptr;
            }
        } else {
            m_obj258->vf09(elapsed);
        }
    }
}

void TtlMenuFigureSelect::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    if (m_obj250 != nullptr && !sub_14066d5a0(m_obj250)) m_obj250->vf11(context);
    if (m_obj258 != nullptr && !sub_14066d5a0(m_obj258)) m_obj258->vf11(context);
    if (m_obj220 != nullptr && !sub_14066d5a0(m_obj220)) m_obj220->vf11(context);
    if (m_obj280 != nullptr && !sub_14066d5a0(m_obj280)) m_obj280->vf11(context);
    if (m_flag218 == 0) m_obj210->vf11(context);
    if (m_obj268 != nullptr && !sub_14066d5a0(m_obj268)) m_obj268->vf11(context);
    if (m_obj230 != nullptr && !sub_14066d5a0(m_obj230)) m_obj230->vf11(context);
    if (m_obj260 != nullptr && !sub_14066d5a0(m_obj260)) m_obj260->vf11(context);
    if (m_obj240 != nullptr && !sub_14066d5a0(m_obj240)) m_obj240->vf11(context);
    if (m_obj298 != nullptr && !sub_14066d5a0(m_obj298)) m_obj298->vf11(context);
    if (m_obj248 != nullptr && !sub_14066d5a0(m_obj248)) m_obj248->vf11(context);
    if (m_obj278 != nullptr && !sub_14066d5a0(m_obj278)) m_obj278->vf11(context);
    if (m_obj270 != nullptr && !sub_14066d5a0(m_obj270)) m_obj270->vf11(context);
    if (m_obj288 != nullptr && !sub_14066d5a0(m_obj288)) m_obj288->vf11(context);
    if (m_obj2c0 != nullptr && !sub_14066d5a0(m_obj2c0)) m_obj2c0->vf11(context);
}

void TtlMenuFigureSelect::vf14(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        int figure = static_cast<int>(event->first_number);
        m_unk344 = 0;
        m_figure1fc = figure;
        Func8BA360();
        if (m_obj250 != nullptr) sub_1408bfc60(m_obj250);
        m_state1f8 = 3;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
