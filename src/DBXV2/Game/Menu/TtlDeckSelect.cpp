#include "Game/Menu/TtlDeckSelect.h"

namespace XG {
namespace Game {
namespace Menu {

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

}  // namespace Menu
}  // namespace Game
}  // namespace XG
