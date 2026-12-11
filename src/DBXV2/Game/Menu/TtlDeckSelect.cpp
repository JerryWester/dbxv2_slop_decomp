#include "Game/Menu/TtlDeckSelect.h"
#include "XG/OggyDataValues.h"

namespace XG {
namespace Game {
namespace Menu {

extern void* g_menu_singleton_141568158;
int sub_1402f32e0(void* menu);
int sub_14066d5a0(OggyBase* self);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);

TtlDeckSelect::~TtlDeckSelect() {
    if (m_unk288 == 0) {
        TtlDeckSave* save = g_ttl_deck_sys_8310->GetDeckSave();
        if (save != nullptr) {
            for (int i = 0; i < 32u; ++i) {
                const unsigned short* deck = save->GetDeck(static_cast<unsigned char>(i));
                if (deck != nullptr) {
                    for (int j = 0; j < 5; ++j) {
                        if (m_deck_snapshot[i][j] != deck[j]) {
                            TtlDeckFunc8CDA30(1);
                            i = 32;
                            break;
                        }
                    }
                }
            }
        }
    }

    if (m_sub2b0 != nullptr && Func66D5A0() == 0) {
        m_sub2b0->Finalize();
    }

    if (m_fes220 != nullptr) { delete m_fes220; m_fes220 = nullptr; }
    if (m_sub260 != nullptr) { delete m_sub260; m_sub260 = nullptr; }
    if (m_obj240 != nullptr) { delete m_obj240; m_obj240 = nullptr; }
    if (m_obj238 != nullptr) { delete m_obj238; m_obj238 = nullptr; }
    if (m_obj268 != nullptr) { delete m_obj268; m_obj268 = nullptr; }
    if (m_unk230 == 0) {
        if (m_obj228 != nullptr) { delete m_obj228; m_obj228 = nullptr; }
    }
    if (m_obj248 != nullptr) { delete m_obj248; m_obj248 = nullptr; }
    if (m_sub2b0 != nullptr) { delete m_sub2b0; m_sub2b0 = nullptr; }
    if (m_obj270 != nullptr) { delete m_obj270; m_obj270 = nullptr; }
    if (m_obj250 != nullptr) { delete m_obj250; m_obj250 = nullptr; }

    if (m_unk288 != 0 && Func66D580() != 0) {
        TtlDeckObj630* obj = g_ttl_deck_sys_81d0->m_obj630;
        if (obj != nullptr) {
            obj->Func8D4820(0);
            obj->Func8D4810(0);
        }
        TtlDeckObj* obj2 = g_ttl_deck_sys_81d0->Func668CD0();
        if (obj2 != nullptr) {
            obj2->Func8A6F90();
        }
    }

    Func2C7810();
}

void TtlDeckSelect::vf09(float elapsed) {
    if (m_ui40 != nullptr) {
        OggyDataValues values(1);
        values.SetInt(0, sub_1402f32e0(g_menu_singleton_141568158));
        auto* interface = m_ui40->interface;
        interface->set_member(m_ui40, m_member210, nullptr, values.GetCount(), values.GetData());
    }
    if ((this->*m_procs400[m_state218])(elapsed)) return;
    OggyBase::vf09(elapsed);
    if (m_unk2a8 > 0 && m_unk298) {
        int value = Func8A8460();
        Func8A8740(value, value < 10);
    }
    if (Common::OggyUiPrefix* ui = m_ui40) sub_140698b90(sub_140698980(), ui, &m_value3f8);
    if (m_obj268) m_obj268->vf09(elapsed);
    if (m_obj240) m_obj240->vf09(elapsed);
    if (m_obj238 && !sub_14066d5a0(m_obj238)) m_obj238->vf09(elapsed);
    if (m_obj228 && !m_unk230) m_obj228->vf09(elapsed);
    if (m_obj248 && !sub_14066d5a0(m_obj248)) m_obj248->vf09(elapsed);
    if (m_obj250 && !sub_14066d5a0(m_obj250)) m_obj250->vf09(elapsed);
    if (m_obj270) {
        if (sub_14066d5a0(m_obj270)) {
            if (m_obj270) {
                delete m_obj270;
                m_obj270 = nullptr;
            }
        } else {
            m_obj270->vf09(elapsed);
        }
    }
}

void TtlDeckSelect::vf11(Eva::EmDrawContext* ctx) {
    if (m_obj248 && !sub_14066d5a0(m_obj248) && m_state218 != 2) m_obj248->vf11(ctx);
    OggyBase::vf11(ctx);
    if (m_obj238 && !sub_14066d5a0(m_obj238) && (m_state218 == 1 || m_state218 == 5)) m_obj238->vf11(ctx);
    if (m_obj250 && !sub_14066d5a0(m_obj250)) m_obj250->vf11(ctx);
    if (m_obj268 && !sub_14066d5a0(m_obj268)) m_obj268->vf11(ctx);
    if (m_obj270 && !sub_14066d5a0(m_obj270)) m_obj270->vf11(ctx);
    if (m_obj240) m_obj240->vf11(ctx);
    if (m_obj228 && !m_unk230) m_obj228->vf11(ctx);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
