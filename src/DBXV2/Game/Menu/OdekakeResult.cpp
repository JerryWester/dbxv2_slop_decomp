#include "Game/Menu/OdekakeResult.h"
#include "Game/Menu/RecordEmotion.h"

namespace XG {
namespace Game {
namespace Menu {

OdekakeResult::~OdekakeResult() {
    if (m_obj200 != nullptr) {
        delete m_obj200;
        m_obj200 = nullptr;
    }
    if (m_obj878 != nullptr) {
        delete m_obj878;
        m_obj878 = nullptr;
    }
    if (m_obj880 != nullptr) {
        delete m_obj880;
        m_obj880 = nullptr;
    }
    if (m_sub870 != nullptr) {
        delete m_sub870;
        m_sub870 = nullptr;
    }

    vf03();
}

void sub_1402c82a0(Common::OggyBase* self, int index, int value);
int sub_1403613f0(void* handle, int cue, int priority, int mode, int unused, int flags);
void sub_140361d00(void* handle, int fade_ms);
int sub_140855a70(int page, int count);
int nt_save_flags_and_unlocks_140856EE0();
int sub_1408589a0(int page);
extern int dat_1410e0b28;

void OdekakeResult::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07() && m_obj200->IsReady() && m_obj878->IsReady() &&
            m_obj880->IsReady()) {
            OggyBase::vf08(1, -1, -1);
            m_obj880->Func56490(0x4e, 0, 0);
        }
        return;
    }
    StateFunc states[10] = {
        &OdekakeResult::State0, &OdekakeResult::State1, &OdekakeResult::State2,
        &OdekakeResult::State3, &OdekakeResult::State4, &OdekakeResult::State5,
        &OdekakeResult::State6, &OdekakeResult::State7, &OdekakeResult::State8,
        &OdekakeResult::State9,
    };
    StateFunc state = states[m_state];
    (this->*state)();
    if (m_obj200 != nullptr) m_obj200->Update(elapsed);
    if (m_obj878 != nullptr) m_obj878->Update(elapsed);
    if (m_obj880 != nullptr) m_obj880->Update(elapsed);
    OggyBase::vf09(elapsed);
}

void OdekakeResult::vf11(Eva::EmDrawContext* ctx) {
    OggyBase::vf11(ctx);
    if (m_obj200 != nullptr) m_obj200->Draw(ctx);
    if (m_obj878 != nullptr) m_obj878->Draw(ctx);
    if (m_obj880 != nullptr) m_obj880->Draw(ctx);
}

void OdekakeResult::vf14(const OggyEventPrefix* event) {
    if (event->value_count < 1 || event->value_type != 4) {
        return;
    }
    switch (m_state) {
    case 2: {
        int page = m_page;
        int count = m_unk858 + m_unk860;
        m_unk890 = 2.0f;
        while (sub_140855a70(m_page, count) < 0) {
            int cur = m_page;
            if (cur >= nt_save_flags_and_unlocks_140856EE0()) break;
            m_page = cur + 1;
            m_unk888 += sub_1408589a0(m_page);
        }
        if (page == m_page) return;
        sub_140361d00(m_se_fields.service_handle, 500);
        sub_1402c82a0(this, 10, m_page);
        g_record_sys_8310->Func828B40(-1)->Get();
        m_obj878->Func55CCC0(m_unk88c, m_unk888 + m_unk88c);
        break;
    }
    case 3:
        m_unk890 = 2.0f;
        break;
    case 5:
        m_state = 6;
        break;
    case 8:
        sub_1402c82a0(this, 0x39, 1);
        sub_1403613f0(m_se_fields.service_handle, dat_1410e0b28, 0, 0, 0, 0);
        m_state = 0;
        break;
    }
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
