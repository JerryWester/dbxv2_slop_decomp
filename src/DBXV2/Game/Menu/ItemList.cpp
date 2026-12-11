#include "Game/Menu/ItemList.h"

#include <cstdint>

namespace XG {
namespace Game {
namespace Menu {

extern void* dat_1415681d0;
extern void* g_141568310;
struct ItemListNetState {
    unsigned char m_pad000[0x8cc];
    int m_refresh8cc;  // +0x8cc
};
extern ItemListNetState* g_141568158;
int sub_14066d5a0(OggyBase* self);
int sub_14066d580(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);
void sub_14066d890(OggyBase* self, int first, int second, int third);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);
void* sub_140668cc0(void* service);
void sub_1406971d0(void* menu, int category, int cue);
void sub_1402c7560(OggyBase* child, int index, int value);
void sub_140656490(OggyBase* child, int index, int first, int second);
void* sub_14004b9b0(void* system);
unsigned int sub_140833ff0(void* state);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
void sub_1402c77b0(Common::OggyBase* self);
int sub_1404f5700(CSDetailWindow* detail);
void sub_1404f5780(CSDetailWindow* detail, int mode, int first, int second);
int sub_14058e810(OggyBase* child, int* selection);
void sub_14058e9d0(OggyBase* child);
int sub_140619780();
int sub_140619af0();

// dat_1410b88a0: list kinds picked by the sort dialog.
static const int s_sort_kinds[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

ItemList::~ItemList() {
    if (Func66D5E0(4) != 0) {
        Func2C8420(1, 4);
        Func66DBD0();
    } else {
        Func2C8420(0, 4);
    }

    if (m_obj300 != nullptr) {
        delete m_obj300;
        m_obj300 = nullptr;
    }
    if (m_obj308 != nullptr) {
        delete m_obj308;
        m_obj308 = nullptr;
    }
    if (m_obj310 != nullptr) {
        delete m_obj310;
        m_obj310 = nullptr;
    }
    if (m_sub278 != nullptr) {
        delete m_sub278;
        m_sub278 = nullptr;
    }
    if (m_obj318 != nullptr) {
        delete m_obj318;
        m_obj318 = nullptr;
    }
    if (m_obj320 != nullptr) {
        delete m_obj320;
        m_obj320 = nullptr;
    }
    if (m_obj328 != nullptr) {
        delete m_obj328;
        m_obj328 = nullptr;
    }
    if (m_obj330 != nullptr) {
        delete m_obj330;
        m_obj330 = nullptr;
    }
}

// NON_MATCHING: same calls, members and control flow. Three local codegen
// differences remain (#572). Retail picks the guide id with branches where
// this build uses cmov. Retail keeps the multi-select test as != 0 then < 0,
// which this build folds into one compare. Retail does not rotate the
// selected-entry search loop. The other differences are offset shifts.
void ItemList::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    Common::OggyUiPrefix* ui = m_ui40;
    if (ui == nullptr) {
        if (!OggyBase::vf07()) return;
        if (m_obj300 != nullptr && !m_obj300->vf07()) return;
        if (m_obj308 != nullptr && !m_obj308->vf07()) return;
        if (m_obj310 != nullptr && !m_obj310->vf07()) return;
        if (m_obj318 != nullptr && !m_obj318->vf07()) return;
        if (m_obj320 != nullptr && !m_obj320->vf07()) return;
        if (m_obj328 != nullptr && !m_obj328->vf07()) return;
        OggyBase::vf08(1, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
        if (Func66D5E0(4)) {
            Func2C8420(1, 4);
        } else {
            sub_14066d890(this, 4, 0, 0);
        }
        m_dirty1f4 = 1;
        if (m_loaded274 == 0) Func546540();
        unsigned int mode = m_mode1f0;
        if (mode > 2) {
            if (mode == 3) sub_1406971d0(sub_140668cc0(dat_1415681d0), 0x12, 0xe);
        } else {
            sub_1406971d0(sub_140668cc0(dat_1415681d0), 0xd, 0xb);
        }
        if (m_obj310 != nullptr) {
            sub_1402c7560(m_obj310, 0x17, 2);
            int mode = m_mode1f0;
            int guide = 0x1f;
            if (mode == 2) {
                guide = 0x1e;
            } else if (mode == 3) {
                guide = 0x25;
            }
            sub_140656490(m_obj310, guide, 0, 0);
        }
        if (m_obj318 != nullptr) sub_1402c7560(m_obj318, 0x17, 2);
        if (void* state = sub_14004b9b0(g_141568310)) sub_1402c82a0(this, 3, sub_140833ff0(state));
        m_member538 = m_ui40->interface->lookup(m_ui40, "requestListEnd");
        return;
    }

    sub_140698b90(sub_140698980(), ui, &m_value540);
    if (m_notify2f4 != 0 && m_callback2a0 != nullptr) {
        ItemListCallback callback = m_callback2a0;
        int multi = m_multi2f8 != 0;
        int index = m_index234;
        int kind = index >= 0 && index < static_cast<int>(m_vec210.size()) ? m_vec210[index].m_kind00 : -1;
        int item = index >= 0 && index < static_cast<int>(m_vec210.size()) ? m_vec210[index].m_item04 : -1;
        if (multi && m_multi2f8 < 0) {
            for (unsigned int i = 0; i < m_vec1f8.size(); ++i) {
                if (m_vec1f8[i].m_selected0a4 != 0) {
                    kind = m_vec1f8[i].m_kind00;
                    item = m_vec1f8[i].m_item04;
                    break;
                }
            }
        }
        callback(multi, kind >= 10 && kind <= 15 ? kind - 10 : kind, item, m_context2a8);
        m_notify2f4 = 0;
        m_multi2f8 = 0;
    }

    switch (m_state26c) {
    case 0:
        if (m_obj318 != nullptr) {
            if (!sub_1404f5700(m_obj318)) break;
            if (m_obj318->m_kind1fc == 5 && m_obj318->m_state200 == 2) break;
        }
        sub_14066d830(this, 1, 1);
        m_dirty1f4 = 1;
        m_vec1f8.clear();
        m_vec210.clear();
        ++m_state26c;
        break;
    case 2:
        OggyBase::vf08(1, -1, -1);
        m_ui40->interface->refresh_slot31(m_ui40);
        Func2C8420(1, 4);
        m_dirty1f4 = 1;
        Func546540();
        m_state26c = -1;
        break;
    }

    OggyBase::vf09(elapsed);
    if (m_obj310 != nullptr) m_obj310->vf09(elapsed);
    if (m_obj318 != nullptr) m_obj318->vf09(elapsed);
    if (m_mode1f0 == 10 && m_obj330 != nullptr && m_value358 == 1) {
        m_obj330->vf09(elapsed);
        if (sub_14066d5a0(m_obj330)) {
            sub_14066d580(m_obj330);
            if (m_obj330 != nullptr) {
                delete m_obj330;
                m_obj330 = nullptr;
            }
            m_value358 = -1;
            sub_1402c82a0(this, 2, m_pending240);
            m_pending240 = 0;
            Func541E60();
            m_notify2f4 = 1;
        }
    }
    Func5484C0(elapsed);
    Func5487B0(elapsed);
    if (m_obj308 != nullptr) {
        if (sub_14066d5a0(m_obj308)) {
            int selection = 0;
            if (sub_14058e810(m_obj308, &selection)) {
                m_value52c = 0;
                m_kind528 = s_sort_kinds[selection];
                Func543070();
            } else {
                sub_1402c82a0(this, 2, 0);
            }
            sub_14058e9d0(m_obj308);
            sub_1402c77b0(m_obj308);
        }
        m_obj308->vf09(elapsed);
    }
    if (m_obj320 != nullptr && m_obj330 == nullptr) {
        m_obj320->vf09(elapsed);
        if (m_pending240 != 0 && sub_1404f5700(m_obj320)) {
            int state = m_obj320->m_state200;
            if (state == 1 && m_value35c == 0) {
                if (sub_140619780()) {
                    sub_1404f5780(m_obj320, 5, 0, 0);
                    m_value35c = 1;
                }
            } else if (!(m_obj320->m_kind1fc == 5 && state == 2) && m_value35c != 0) {
                m_value35c = 0;
                sub_1402c77b0(m_obj320);
                if (m_value354 != 0) {
                    Func542D90(1);
                    m_value354 = 0;
                } else {
                    sub_1402c82a0(this, 2, m_pending240);
                    m_pending240 = 0;
                    Func541E60();
                    m_notify2f4 = 1;
                }
            }
        }
    }
    if (m_mode1f0 == 3 && sub_140619af0()) {
        int page = 0;
        if (m_page230 + 1 < 2) page = m_page230 + 1;
        if (m_page230 != page) {
            m_page230 = page;
            Func541E60();
        }
    }
    int mode = m_mode1f0;
    if (mode == 2 || mode == 14) {
        if (m_refresh544 != 0) {
            if (m_obj318 != nullptr) {
                Func541E60();
                m_refresh544 = 0;
            } else if (mode == 14) {
                m_notify2f4 = m_multi2f8 == 0;
                m_refresh544 = 0;
            }
        }
        if (g_141568158->m_refresh8cc != 0) m_refresh544 = 1;
    }
}

void ItemList::vf13(const OggyEventPrefix*) {
    m_state26c = 0;
    if (m_obj310 != nullptr) sub_140656490(m_obj310, 0, 0, 0);
    switch (m_mode1f0) {
    case 10:
    case 13:
    case 14:
    case 15:
    case 18:
        m_flag2f0 = 1;
        m_notify2f4 = 1;
        break;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
