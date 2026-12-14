#include "Game/Battle/AllstarHUD.h"
#include "Game/Battle/AllstarBuffSetting.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Quest/Style/StyleAllstarBattle.h"
#include "XG/Heap.h"
#include <cmath>
#include <vector>

namespace XG { namespace Game {
namespace Menu {
// Existing external game UI helper ABIs, shared with other menu consumers.
void sub_1402c8040(OggyBase*, int, const char*, int, int);
void sub_1402c83e0(OggyBase*, int, int);
void sub_1402c7560(OggyBase*, int, int);
void sub_1402c82a0(OggyBase*, int, unsigned int);
void sub_1402c8340(OggyBase*, int, const wchar_t*);
void sub_140656490(OggyBase*, int, int, int);
void sub_14066d830(OggyBase*, int, int);
void sub_1403638f0(int, int, int, int, void*, void*, void*, float, int, int, int);
}
namespace Battle {

// Borrowed quest-system fields accessed by this HUD; not a full nominal type.
struct AllstarQuestView {
    unsigned char m_unknown000[0x900];
    void* m_text900;
    unsigned char m_unknown908[0xf8];
    Quest::QuestStyleInterface* m_typea00;
    unsigned char m_unknowna08[0x18];
    Quest::Style::StyleAllstarBattle* m_stylea20;
};
extern AllstarQuestView* g_1415681b8;
extern const char* const g_allstar_files[2];      // 0x141486cd8
extern const char* const g_allstar_text_names[3]; // 0x141486cf0
extern const wchar_t* const g_allstar_empty_text; // 0x141486d08
AllstarBuffSetting* sub_14008f5e0(AllstarQuestView*);
AllstarBuffSetting* sub_1402510f0(Quest::Style::StyleAllstarBattle*);
void* sub_140800870(void* table, int kind);
const wchar_t* sub_1402c9580(void* table, const char* name, int flags);

AllstarHUD::AllstarHUD()
    : OggyBaseSe(2, 102), m_state1f0(0), m_selection1f4(0), m_elapsed1f8(0.0f) {
    for (size_t i = 0; i < 5; ++i) {
        for (int j = 0; j < 12; ++j) {
            m_data1fc.m_profiles08[0][i][j] = 0.0f;
            m_data1fc.m_profiles08[1][i][j] = 0.0f;
        }
        m_data1fc.m_ids1e8[0][i] = -1;
        m_data1fc.m_ids1e8[1][i] = -1;
    }
    m_guide470 = nullptr;
    for (int i = 0; i < 2; ++i) Menu::sub_1402c8040(this, i, g_allstar_files[i], 1, 1);
    Menu::sub_1402c83e0(this, 0, 1);
    Menu::OggyBase::vf05();
    sub_1402c75d0(0x13);
    Menu::sub_1402c7560(this, 0x17, 0xffffd);
}

inline AllstarHUD::~AllstarHUD() {
    if (m_guide470) {
        delete m_guide470;
        m_guide470 = nullptr;
    }
}

void AllstarHUD::vf13(const Menu::OggyEventPrefix*) {
    Menu::sub_14066d830(this, 1, 1);
}

void AllstarHUD::vf14(const Menu::OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4) {
        m_state1f0 |= 0x20;
        m_selection1f4 = static_cast<int>(event->first_number);
    }
}

void AllstarHUD::vf17(const Menu::OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    const Menu::EventNumbersPrefix* values = reinterpret_cast<const Menu::EventNumbersPrefix*>(event);
    int value = static_cast<int>(values->second_number);
    switch (static_cast<int>(event->first_number)) {
    case 0: m_selection1f4 = value; break;
    case 1: ApplyData(&m_data1fc); break;
    case 2: Menu::sub_1403638f0(0x288, 0, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0); break;
    case 3: Menu::sub_1403638f0(0x288, 1, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0); break;
    case 4: Menu::sub_1403638f0(0x288, 2, -1, 0, nullptr, nullptr, nullptr, -1.0f, 0, 0, 0); break;
    }
}

void AllstarHUD::vf11(Eva::EmDrawContext* ctx) {
    if (m_state1f0 & 0x10) {
        Menu::OggyBase::vf11(ctx);
        if (m_guide470) m_guide470->vf11(ctx);
    }
}

void AllstarHUD::vf09(float elapsed) {
    if (!(m_state1f0 & 0x10)) return;
    if (m_state1f0 & 4) {
        if (!m_ui40) {
            if (!Menu::OggyBase::vf07()) return;
            Menu::OggyBase::vf08(1, -1, -1);
        }
        if (m_guide470 && !m_guide470->vf07()) return;
        m_state1f0 = (m_state1f0 & ~4U) | 8;
    }
    if (m_state1f0 & 8) {
        if (m_guide470) Menu::sub_140656490(m_guide470, 1, 0, 0);
        m_state1f0 &= ~8U;
    }
    if (!(m_state1f0 & 0x100)) {
        m_elapsed1f8 += elapsed;
        if (m_elapsed1f8 >= 0.5f) {
            m_state1f0 |= 0x100;
            Menu::sub_1402c82a0(this, 100, 1);
        }
    }
    if (m_guide470) m_guide470->vf09(elapsed);
    Menu::OggyBase::vf09(elapsed);
    if (m_state1f0 & 1) return;
    if (!(m_state1f0 & 0x22)) return;
    AllstarQuestView* quest = g_1415681b8;
    if (!quest) return;
    AllstarBuffSetting* setting = sub_14008f5e0(quest);
    if (!setting) return;
    if (m_selection1f4 == 4) {
        if (!(m_state1f0 & 0x80) && quest->m_typea00 && quest->m_typea00->GetType() == 7)
            quest->m_stylea20->IncrementCount28();
    } else {
        if (m_state1f0 & 0x20) {
            std::vector<unsigned short> values;
            int id = (m_state1f0 & 0x80) ? m_data1fc.m_ids1e8[1][m_selection1f4]
                                       : m_data1fc.m_ids1e8[0][m_selection1f4];
            setting->Func091A40(id, &values);
            for (int i = 0; static_cast<size_t>(i) < values.size(); ++i)
                setting->Func091580(values[i]);
            setting->Func091600();
        }
        if ((m_state1f0 & 0xe0) == 0x60) {
            m_state1f0 = (m_state1f0 & ~0x60U) | 0x81;
            Menu::sub_1402c82a0(this, 1, 1);
            Menu::sub_1402c82a0(this, 101, 1);
            return;
        }
    }
    m_state1f0 &= ~0x22U;
    Menu::sub_1402c82a0(this, 101, 1);
    if (m_guide470) Menu::sub_140656490(m_guide470, 0, 0, 0);
    m_state1f0 = (m_state1f0 & ~0x100U) | 1;
    m_elapsed1f8 = 0.0f;
}

// Native formatting first classifies the kind, then dispatches the rate path.
static inline bool IsRateKind(int kind) {
    switch (kind) {
    case 1: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11: return true;
    default: return false;
    }
}

void AllstarHUD::ApplyData(const AllstarHUDData* data) {
    bool alternate = (m_state1f0 & 0x80) != 0;
    if ((m_state1f0 & 0x10) && !alternate) return;
    AllstarQuestView* quest = g_1415681b8;
    if (!quest || !quest->m_typea00 || quest->m_typea00->GetType() != 7) return;
    AllstarBuffSetting* setting = sub_1402510f0(quest->m_stylea20);
    if (!setting) return;
    void* text = quest->m_text900;
    if (!text) return;
    AllstarHUDRecord records[5];
    float profiles[5][12];
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 12; ++j)
            profiles[i][j] = alternate ? data->m_profiles08[1][i][j] : data->m_profiles08[0][i][j];
        records[i] = alternate ? data->m_records1fc[1][i] : data->m_records1fc[0][i];
    }
    void* table = sub_140800870(text, 0x12);
    Menu::sub_1402c82a0(this, 1, 0);
    Menu::sub_1402c82a0(this, 2, alternate);
    const wchar_t* first = g_allstar_empty_text;
    const wchar_t* second = first;
    if (table) {
        first = sub_1402c9580(table, g_allstar_text_names[0], 0);
        second = sub_1402c9580(table, g_allstar_text_names[1], 0);
    }
    Menu::sub_1402c8340(this, 0, first);
    Menu::sub_1402c8340(this, 3, second);
    for (int i = 0; i < 5; ++i) {
        if (table) {
            const char* label = i == 4 ? g_allstar_text_names[2] : GetLabel(records[i].m_id00);
            Menu::sub_1402c8340(this, i + 4, sub_1402c9580(table, label, 0));
        }
        for (int j = 0; j < 12; ++j) {
            int kind = records[i].m_kind08;
            float value;
            if (IsRateKind(kind)) {
                switch (kind) {
                case 1: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
                    value = profiles[i][j] * 100.0f;
                    if (static_cast<unsigned int>(j - 8) <= 3) value = -value;
                    break;
                default: continue;
                }
            } else {
                if (j == 0) profiles[i][j] *= 10.0f;
                value = profiles[i][j];
            }
            Menu::sub_1402c82a0(this, i * 12 + 9 + j, static_cast<int>(value));
        }
        Menu::sub_1402c82a0(this, i + 0x45, records[i].m_kind08);
    }
    for (int j = 0; j < 12; ++j) {
        if (table) Menu::sub_1402c8340(this, j + 0x4a, sub_1402c9580(table, GetLabel(j), 0));
        float value;
        if (IsRateKind(j)) {
            switch (j) {
            case 1: case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
                value = std::round((setting->Func0919C0(j) - 1.0f) * 1000.0f) * 0.1f;
                if (static_cast<unsigned int>(j - 8) <= 3) value = -value;
                break;
            default: continue;
            }
        } else {
            value = setting->Func091950(j);
            if (j == 0) value *= 10.0f;
        }
        Menu::sub_1402c82a0(this, j + 0x56, static_cast<int>(value));
    }
    Menu::sub_14066d830(this, 1, 0);
    m_state1f0 = (m_state1f0 & ~0x23U) | 0x10;
    if (data->m_value04) m_state1f0 |= 0x40;
    else m_state1f0 &= ~0x40U;
    m_state1f0 &= ~0x100U;
    m_elapsed1f8 = 0.0f;
    Menu::sub_1402c82a0(this, 0x62, data->m_value00);
    Menu::sub_1402c82a0(this, 0x63, 0);
    Menu::sub_1402c82a0(this, 0x64, 0);
    Menu::sub_1402c82a0(this, 0x65, 0);
    m_data1fc = *data;
    if (!m_guide470) {
        m_guide470 = XG_NEW Menu::ButtonGuide();
        m_state1f0 = (m_state1f0 | 4) & ~8U;
    }
}

const char* AllstarHUD::GetLabel(int index) {
    const char* result = "";
    switch (index) {
    case 0: result = "BHD_ASQ_00_00"; break;
    case 1: result = "BHD_ASQ_00_03"; break;
    case 2: result = "BHD_ASQ_00_01"; break;
    case 3: result = "BHD_ASQ_00_02"; break;
    case 4: result = "BHD_ASQ_00_04"; break;
    case 5: result = "BHD_ASQ_00_06"; break;
    case 6: result = "BHD_ASQ_00_05"; break;
    case 7: result = "BHD_ASQ_00_07"; break;
    case 8: result = "BHD_ASQ_00_08"; break;
    case 9: result = "BHD_ASQ_00_10"; break;
    case 10: result = "BHD_ASQ_00_09"; break;
    case 11: result = "BHD_ASQ_00_11"; break;
    case 100: result = "BHD_ASQ_01_00"; break;
    case 101: result = "BHD_ASQ_01_01"; break;
    case 102: result = "BHD_ASQ_01_02"; break;
    case 103: result = "BHD_ASQ_01_03"; break;
    case 104: result = "BHD_ASQ_01_04"; break;
    case 105: result = "BHD_ASQ_01_05"; break;
    case 106: result = "BHD_ASQ_01_06"; break;
    }
    return result;
}

}}}
