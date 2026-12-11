#include "Game/Menu/TtlDeckSelect.h"
#include "XG/OggyDataValues.h"
#include "Game/Menu/ButtonGuide.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Menu {

extern void* g_menu_singleton_141568158;
int sub_1402f32e0(void* menu);
int sub_14066d5a0(OggyBase* self);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c7560(OggyBase* self, int index, int value);
// dat_1414c4020: the DECKSELE iggy and iggytex paths.
extern const char* const g_ttl_deck_select_resources[2];

TtlDeckSelect::TtlDeckSelect(int mode, OggyBase* guide)
    : OggyBaseSe(2, 0x4e),
      m_state218(0),
      m_fes220(nullptr),
      m_obj228(guide),
      m_unk230(guide != nullptr),
      m_obj238(nullptr),
      m_obj240(nullptr),
      m_obj248(nullptr),
      m_obj250(nullptr),
      m_flag258(false),
      m_sub260(nullptr),
      m_obj268(nullptr),
      m_obj270(nullptr),
      m_unk278(nullptr),
      m_unk280(nullptr),
      m_unk288(mode),
      m_unk28c(0),
      m_unk290(0),
      m_unk294(0),
      m_sub2b0(nullptr),
      m_value3f8(-1) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_ttl_deck_select_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
    if (m_unk230 == 0) {
        m_obj228 = new (nullptr, -1, nullptr) ButtonGuide();
    }
    m_fes220 = new (nullptr, -1, nullptr) FesReceptionState();
    m_fes220->RequestTextures(9, 0, 0);
    memset(m_members1f0, 0, sizeof(m_members1f0));
    memset(m_deck_snapshot, 0, sizeof(m_deck_snapshot));
    m_sub260 = new (nullptr, -1, nullptr) KokuzoukoSub260(0x20, 4, 1.0f, 0);
    TtlMenuDetailWindow* detail = new (nullptr, -1, nullptr) TtlMenuDetailWindow(1);
    m_obj238 = detail;
    TtlMenuDetailWindow::Request request;
    request.m_id00 = -1;
    request.m_id04 = -1;
    request.m_unk14 = 0;
    request.m_unk18 = 0;
    request.m_unk1c = false;
    request.m_unk1d = false;
    request.m_unk1e = false;
    request.m_unk1f = false;
    request.m_id08 = -1;
    request.m_id0c = -1;
    request.m_id10 = -1;
    detail->Open(&request, 0, 0);
    m_obj248 = new (nullptr, -1, nullptr) TtlMenuFigureInfo(m_obj228);
    m_procs400[0] = &TtlDeckSelect::Proc8A93B0;
    m_procs400[1] = &TtlDeckSelect::Proc8A8960;
    m_procs400[2] = &TtlDeckSelect::Proc8A9000;
    m_procs400[3] = &TtlDeckSelect::Proc8A89F0;
    m_procs400[4] = &TtlDeckSelect::Proc8A8BF0;
    m_procs400[5] = &TtlDeckSelect::Proc8A8B10;
    m_procs400[6] = &TtlDeckSelect::Proc8A96E0;
    m_procs400[7] = &TtlDeckSelect::Proc8A8C60;
    m_procs400[8] = &TtlDeckSelect::Proc8A8C60;
    m_procs400[9] = &TtlDeckSelect::Proc8A87F0;
    m_procs400[10] = &TtlDeckSelect::Proc8A8BF0Folded;
    m_procs400[11] = &TtlDeckSelect::Proc8A9130;
    m_procs400[12] = &TtlDeckSelect::Proc8A91E0;
    m_procs400[13] = &TtlDeckSelect::Proc8A8BE0;
    m_procs400[14] = &TtlDeckSelect::ProcIdle;
    if (m_unk288 != 0) {
        sub_1402c7560(this, 0x17, 1);
    } else {
        m_sub2b0 = new (nullptr, -1, nullptr) TtlDeckSub2B0();
        m_sub2b0->Load();
        TtlDeckSave* save = g_ttl_deck_sys_8310->GetDeckSave();
        if (save != nullptr) {
            for (int i = 0; i < 32u; ++i) {
                const unsigned short* deck = save->GetDeck(static_cast<unsigned char>(i));
                if (deck != nullptr) {
                    for (int j = 0; j < 5; ++j) {
                        m_deck_snapshot[i][j] = deck[j];
                    }
                }
            }
        }
    }
    m_state218 = 0;
    m_unk2a8 = 0;
    m_unk2ac = 0;
    m_unk298 = 0;
    m_unk2a0 = nullptr;
    static_assert(sizeof(TtlDeckSelect) == 0x4f0, "observed allocation");
}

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
        interface->set_member(m_ui40, m_members1f0[4], nullptr, values.GetCount(), values.GetData());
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
