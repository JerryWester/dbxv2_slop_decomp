#include "Game/Menu/RecordEmotion.h"

extern template void std::vector<XG::Game::Menu::RecordEmotion518Elem>::_Tidy();

namespace XG {
namespace Game {
namespace Menu {

extern void* g_1415681d0;
void* sub_140668cb0(void* service);
int sub_1406791f0(void* service);
int sub_140856d00(int category, int item, int argument);
int sub_14066d5a0(OggyBase* self);
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);
void sub_14066d890(OggyBase* self, int first, int second, int third);
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, std::uintptr_t first, std::uintptr_t second);
void sub_1402c8340(OggyBase* self, int index, const wchar_t* text);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);

RecordEmotion::~RecordEmotion() {
    g_record_sys_8310->Func828C70();
    RecordSaveData* save = g_record_sys_8310->GetSaveData();

    for (int i = 0; i < m_vec1f8.size(); ++i) {
        if (m_vec1f8[i].m_unk04 == 0) {
            save->Func8375D0(i, m_vec1f8[i].m_unk0c == 0);
        }
    }

    for (int i = 0; i < m_vec210.size(); ++i) {
        if (m_vec210[i].m_unk08 != 0 && m_vec210[i].m_unk04 == 0) {
            save->Func837530(i, m_vec210[i].m_unk0c == 0);
        }
    }

    m_vec1f8.clear();
    m_vec210.clear();
    m_vec518.clear();

    Func66DBD0();

    if (m_sub4d8 != nullptr) {
        delete m_sub4d8;
        m_sub4d8 = nullptr;
    }

    Battle::ReleaseCharacterFiles(&m_char_files);
}

// NON_MATCHING: same calls, loops and vector pushes. Retail keeps an rbp
// frame and does not fold the one-entry skip list into a constant compare
// as this build does (#569).
void RecordEmotion::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    Common::OggyUiPrefix* ui = m_ui40;
    if (ui == nullptr) {
        if (!OggyBase::vf07() || !Battle::AreCharacterFilesReady(&m_char_files)) return;
        OggyBase::vf08(0, -1, -1);
        sub_14066d890(this, 4, 0, 0);

        const wchar_t* keys[5] = {
            L"TRD_STR_11_001", L"TRD_STR_11_002", L"TRD_STR_11_004", L"TRD_STR_11_005", L"TRD_STR_11_006",
        };
        for (int i = 0; i < 5; ++i) sub_1402c8340(this, 0x2b + i, sub_14066d170(this, keys[i], 1, 0));
        g_record_sys_8310->GetSaveData();
        sub_1402c82a0(this, 0x3a, 1);

        static int s_emotion_count = sub_1406791f0(sub_140668cb0(g_1415681d0));
        int skipped[1] = {0x34};
        RecordSaveData* save = g_record_sys_8310->GetSaveData();
        for (int i = 0; i < s_emotion_count; ++i) {
            int skip = 0;
            for (unsigned int k = 0; k < 1; ++k) {
                if (i == skipped[k]) skip = 1;
            }
            if (skip) continue;
            int seen = save->Func834CB0(i);
            int owned = sub_140856d00(0x13, i, 0);
            RecordEmotionEntry entry;
            entry.m_unk00 = i;
            entry.m_unk04 = 0;
            entry.m_unk08 = owned > 0;
            entry.m_unk0c = owned > 0 && !seen ? 1 : 0;
            m_vec1f8.push_back(entry);
        }

        save = g_record_sys_8310->GetSaveData();
        RecordEmotionEntry entry;
        entry.m_unk00 = 0;
        entry.m_unk04 = 0;
        entry.m_unk08 = 1;
        entry.m_unk0c = 0;
        m_vec210.push_back(entry);
        for (int i = 1; i < 0x200; ++i) {
            int seen = save->Func834C50(i);
            if (sub_140856d00(0x12, i, 0) > 0) {
                entry.m_unk0c = !seen;
                entry.m_unk08 = 1;
            } else {
                auto it = m_vec518.begin();
                for (; it != m_vec518.end(); ++it) {
                    if (it->m_id04 == i) break;
                }
                if (it == m_vec518.end()) continue;
                entry.m_unk08 = 0;
                entry.m_unk0c = 0;
            }
            entry.m_unk04 = 0;
            entry.m_unk00 = i;
            m_vec210.push_back(entry);
        }
        m_built4b0 = 1;
    } else {
        sub_140698b90(sub_140698980(), ui, &m_value930);
        OggyBase::vf09(elapsed);
    }
}

void RecordEmotion::vf14(const OggyEventPrefix* event) {
    OggyBase::vf14(event);
    int bit;
    switch (m_tab1f4) {
    case 0:
        bit = m_index1f0;
        break;
    case 1:
        bit = m_index1f0 + 2;
        break;
    default:
        return;
    }
    m_bits4ac |= 1u << bit;
}

// NON_MATCHING: retail forwards its second argument to Menu::OggyBase::vf15,
// so slot 15 takes a parameter there; changing that shared signature needs a
// claim on Game/Menu/OggyBase and its overrides (#569).
void RecordEmotion::vf15() {
    if (m_tab1f4 == 1) {
        RecordAccessory* accessory = g_record_sys_8310->Func828B40(-1)->Get();
        Func5B9630(m_index1f0, accessory->Func829130(m_index1f0));
    }
    Func5BA2E0(0);
    OggyBase::vf15();
    sub_1402c82a0(this, 0x2a, 0xffffffff);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
