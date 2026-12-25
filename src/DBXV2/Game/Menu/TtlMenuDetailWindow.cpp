#include "XG/Heap.h"
#include "Game/Menu/TtlMenuDetailWindow.h"

#include <cstring>

#include "Game/Event/TtlBattleCommon.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/TextUtil.h"
#include "XG/OggyDataValues.h"

namespace XG {
namespace Game {
namespace Menu {

extern void* g_1415681d0;            // the menu service
void* sub_140668cb0(void* service);  // its TextTables
const wchar_t* sub_140668d10(void* service, const wchar_t* key, int flags);
const wchar_t* sub_140678c80(const TextTables* texts, int skill);
const wchar_t* sub_140678fe0(const TextTables* texts, int item);
const wchar_t* sub_140618680(void* texts, int index);
int sub_1401db030(const FesReceptionState* state);  // loaded

// The records of the figure tables. GUESS: names; only the used members are known.
struct TtlFigureEntry {
    short m_id;
    short m_picture;
    unsigned char m_unk04;
    unsigned char m_rank;  // GUESS
    unsigned char m_unk06[0x22];
    int m_skill;
    short m_cost;          // GUESS
};
struct TtlPictureEntry {
    unsigned char m_unk00[8];
    int m_character;
    int m_unk0c;
    int m_costume;
};
struct TtlSkillEntry {
    int m_id;
    unsigned char m_unk04[8];
    int m_type;
    int m_unk10;
};
struct TtlItemEntry {
    unsigned char m_unk00[6];
    short m_picture;
    unsigned char m_unk08[4];
    short m_unk0c;
};
const TtlFigureEntry* sub_1408a6c30(const void* table, unsigned short id);
const TtlPictureEntry* sub_1408a6cc0(const void* table, unsigned short picture);
const TtlSkillEntry* sub_1408a6dd0(const void* table, int skill, int unknown);
const TtlSkillEntry* sub_1408a6b30(const void* table, int skill, int unknown);
const TtlItemEntry* sub_1408a6d20(const void* table, int item);

// The values of a figure on a level. GUESS: names.
struct TtlFigureStats {
    TtlFigureStats(unsigned short id, unsigned char level);  // 0x1409210f0
    void sub_1409212a0(TtlFigureBonus bonus);  // adds the bonus

    int m_values[4];
    unsigned char m_unk10;
};
unsigned char sub_140920630(unsigned char value);
int sub_140920580(unsigned short id, unsigned char unknown);

namespace {

enum {
    PICTURES_ITEM = 9,       // kinds of the pictures
    PICTURES_FIGURE = 10,
    PICTURE_NAME_ITEM = 8,   // and of their names
    PICTURE_NAME_FIGURE = 9,
    DEFAULT_PICTURE = 0x65,
    NO_ID = 0xffff,
    FIRST_SPECIAL = 800,     // GUESS: these figures have their own numbers
    END_SPECIAL = 1024,
    FIRST_SKILL_TEXT = 14,
    FIRST_CUSTOM_SKILL_TEXT = 31,
};

const char* s_member_names[2] = {"SetItemImage", "SetFigureImage"};
const char* s_files[2] = {"data/ui/iggy/ttl/DETAILS.iggy", "data/ui/iggy/ttl/DETAILS.iggytex"};

inline const wchar_t* GetNumberText(int id) {
    return sub_140668d10(g_1415681d0, id < FIRST_SPECIAL ? L"TTL_MNU_FIG_01_003" : L"TTL_MNU_FIG_01_006", 0);
}

inline int GetNumber(int id) {
    return id + (id >= FIRST_SPECIAL && id < END_SPECIAL ? 1 - FIRST_SPECIAL : 1);
}

}  // namespace

TtlMenuDetailWindow::TtlMenuDetailWindow(int mode)
    : OggyBaseSe(2, 0x25),
      m_state(kStateNone),
      m_mode(mode),
      m_pictures(nullptr),
      m_texts(nullptr),
      m_item_picture(-1),
      m_is_changed(0),
      m_skill(-1) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, s_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    SetMenuFlagMask(1, 1);
    m_procs[kStateNone] = &TtlMenuDetailWindow::ProcNone;
    m_procs[kStateStart] = &TtlMenuDetailWindow::ProcStart;
    m_procs[kStateItem] = &TtlMenuDetailWindow::ProcItem;
    m_procs[kStateFigure] = &TtlMenuDetailWindow::ProcFigure;
    m_procs[kStateWait] = &TtlMenuDetailWindow::ProcWait;
    m_procs[kStateLoadItem] = &TtlMenuDetailWindow::ProcLoadItem;
    m_procs[kStateLoadFigure] = &TtlMenuDetailWindow::ProcLoadFigure;
    m_procs[kStateSkill] = &TtlMenuDetailWindow::ProcSkill;
    m_procs[kStateClose] = &TtlMenuDetailWindow::ProcClose;
    m_procs[kStateEnd] = &TtlMenuDetailWindow::ProcEnd;
    m_texts = new (nullptr, -1, nullptr) TtlMenuTexts(0x20, 4, 1.0f, 0);
    m_state = kStateNone;
}

inline TtlMenuDetailWindow::~TtlMenuDetailWindow() {
    Common::OggyBase::vf04();
    if (m_pictures != nullptr) {
        delete m_pictures;
        m_pictures = nullptr;
    }
    if (m_texts != nullptr) {
        delete m_texts;
        m_texts = nullptr;
    }
}

void TtlMenuDetailWindow::SetFigure(const TtlFigureInfo& figure, int is_short, int has_guide) {
    if (m_mode != kModeFigure) {
        return;
    }
    if (figure.m_id == -1 && m_figure.m_id == figure.m_id && m_figure.m_level == figure.m_level &&
        m_figure.m_unk14 == figure.m_unk14 && m_figure.m_skills[0] == figure.m_skills[0] &&
        m_figure.m_skills[1] == figure.m_skills[1] && m_figure.m_skills[2] == figure.m_skills[2]) {
        return;
    }
    m_figure = figure;
    SetMenuFlagMask(2, 0);
    SetMenuFlagMask(1, 0);
    SetIntegerSlotValue(0x01, m_mode);
    SetIntegerSlotValue(0x00, is_short != 0);
    SetIntegerSlotValue(0x17, has_guide != 0);
    const int id = m_figure.m_id;
    SetWideStringSlotValue(0x18, GetNumberText(id));
    SetIntegerSlotValue(0x19, GetNumber(id));
    UpdateTexts();
    if (m_state != kStateNone && m_state != kStateStart) {
        if (m_state == kStateLoadFigure) {
            if (m_pictures != nullptr) {
                delete m_pictures;
                m_pictures = nullptr;
            }
        }
        m_is_changed = 0;
        m_state = kStateFigure;
    } else {
        m_state = kStateStart;
    }
}

// Shows a skill or an item, which of them depends on the mode.
void TtlMenuDetailWindow::SetId(int id, int is_short) {
    if (m_mode == kModeSkill) {
        if (is_short == 0 && id == m_skill) {
            return;
        }
        m_skill = id;
        SetMenuFlagMask(2, 0);
        SetMenuFlagMask(1, 0);
        SetIntegerSlotValue(0x03, 1);
        if (id >= 0 && id != NO_ID) {
            const void* skills = Event::g_141581440->Func918AB0()->GetTable2();
            if (skills == nullptr) {
                return;
            }
            const TtlSkillEntry* skill = sub_1408a6b30(skills, id, 0);
            if (skill == nullptr) {
                return;
            }
            const TextTables* texts = static_cast<const TextTables*>(sub_140668cb0(g_1415681d0));
            SetIntegerSlotValue(0x00, is_short != 0);
            SetIntegerSlotValue(0x01, m_mode);
            SetWideStringSlotValue(0x1d, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_003", 0));
            SetWideStringSlotValue(0x1f, texts->Find60(id));
            SetWideStringSlotValue(0x20, texts->Find62(id));
            SetWideStringSlotValue(0x21, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_01_002", 0));
            if (skill->m_id == id) {
                SetIntegerSlotValue(0x22, skill->m_unk10);
                SetWideStringSlotValue(0x1e, sub_140618680(m_texts, skill->m_type + FIRST_CUSTOM_SKILL_TEXT));
            } else {
                SetIntegerSlotValue(0x22, 0);
            }
            if (m_state == kStateNone) {
                m_state = kStateStart;
            }
        } else {
            SetIntegerSlotValue(0x03, -1);
            SetIntegerSlotValue(0x00, 0);
        }
    } else if (m_mode == kModeItem) {
        SetMenuFlagMask(2, 0);
        SetMenuFlagMask(1, 0);
        m_item_picture = -1;
        if (id >= 0 && id != NO_ID) {
            const void* items = Event::g_141581440->Func918AB0()->GetTable3();
            if (items == nullptr) {
                return;
            }
            const TtlItemEntry* item = sub_1408a6d20(items, id);
            if (item == nullptr) {
                return;
            }
            const TextTables* texts = static_cast<const TextTables*>(sub_140668cb0(g_1415681d0));
            SetIntegerSlotValue(0x00, 0);
            SetIntegerSlotValue(0x01, m_mode);
            SetIntegerSlotValue(0x23, item->m_unk0c);
            SetWideStringSlotValue(0x24, sub_140678fe0(texts, id));
            m_item_picture = item->m_picture;
            if (m_state == kStateNone) {
                if (m_pictures != nullptr) {
                    delete m_pictures;
                    m_pictures = nullptr;
                }
                m_pictures = new (nullptr, -1, nullptr) FesReceptionState();
                m_pictures->RequestTextures(PICTURES_ITEM, 0, 0);
                m_state = kStateStart;
            }
        } else {
            SetIntegerSlotValue(0x23, -1);
            SetWideStringSlotValue(0x24, L"");
        }
    }
}

void TtlMenuDetailWindow::vf09(float elapsed) {
    if ((this->*m_procs[m_state])(elapsed) == 0) {
        OggyBase::vf09(elapsed);
    }
}

int TtlMenuDetailWindow::ProcStart(float) {
    if (!OggyBase::vf07()) {
        return 1;
    }
    if (m_pictures != nullptr && !sub_1401db030(m_pictures)) {
        return 1;
    }
    if (m_mode == kModeFigure) {
        OggyBase::vf08(0, -1, PICTURES_FIGURE);
        const char** name = s_member_names;
        std::uintptr_t* member = m_members1f0;
        for (int i = 0; i < MEMBER_NUM; ++i) {
            *member++ = m_ui40->interface->lookup(m_ui40, *name++);
        }
        m_state = kStateFigure;
    } else if (m_mode == kModeSkill) {
        OggyBase::vf08(1, -1, -1);
        m_state = kStateSkill;
    } else {
        OggyBase::vf08(0, -1, PICTURES_ITEM);
        const char** name = s_member_names;
        std::uintptr_t* member = m_members1f0;
        for (int i = 0; i < MEMBER_NUM; ++i) {
            *member++ = m_ui40->interface->lookup(m_ui40, *name++);
        }
        m_pictures->Register(PICTURES_ITEM, nullptr);
        m_state = kStateItem;
    }
    return 0;
}

int TtlMenuDetailWindow::ProcClose(float) {
    SetMenuFlagMask(1, 1);
    m_state = kStateEnd;
    return 0;
}

int TtlMenuDetailWindow::ProcLoadFigure(float) {
    if (m_is_changed && m_pictures != nullptr && sub_1401db030(m_pictures)) {
        m_pictures->Register(PICTURES_FIGURE, nullptr);
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            std::wstring name;
            m_pictures->GetTextureName(&name, PICTURE_NAME_FIGURE, 0, nullptr, 0, nullptr);
            if (!name.empty()) {
                values.SetWideString(0, name.c_str());
            } else {
                values.SetWideString(0, nullptr);
            }
            m_ui40->interface->set_member(m_ui40, m_members1f0[MEMBER_FIGURE], nullptr, values.GetCount(),
                                          values.GetData());
        }
        m_is_changed = 0;
        m_state = kStateFigure;
    }
    return 0;
}

int TtlMenuDetailWindow::ProcFigure(float) {
    if (m_figure.m_id >= 0 && m_is_changed) {
        int picture = DEFAULT_PICTURE;
        const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
        if (figures != nullptr) {
            const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_figure.m_id));
            if (figure != nullptr && 0 < figure->m_picture) {
                picture = figure->m_picture;
            }
        }
        if (m_pictures != nullptr) {
            delete m_pictures;
            m_pictures = nullptr;
        }
        m_pictures = new (nullptr, -1, nullptr) FesReceptionState();
        m_pictures->RequestTextures(PICTURES_FIGURE, picture, 0);
        m_state = kStateLoadFigure;
    }
    return 0;
}

int TtlMenuDetailWindow::ProcLoadItem(float) {
    if (m_is_changed && sub_1401db030(m_pictures)) {
        if (m_ui40 != nullptr) {
            OggyDataValues values(1);
            std::wstring name;
            m_pictures->GetTextureName(&name, PICTURE_NAME_ITEM, m_item_picture, nullptr, 0, nullptr);
            if (!name.empty()) {
                values.SetWideString(0, name.c_str());
            } else {
                values.SetWideString(0, nullptr);
            }
            m_ui40->interface->set_member(m_ui40, m_members1f0[MEMBER_ITEM], nullptr, values.GetCount(),
                                          values.GetData());
        }
        m_is_changed = 0;
        m_state = kStateItem;
    }
    return 0;
}

int TtlMenuDetailWindow::ProcItem(float) {
    if (m_is_changed) {
        m_state = kStateLoadItem;
    }
    return 0;
}

void TtlMenuDetailWindow::UpdateTexts() {
    SetIntegerSlotValue(0x03, m_figure.m_level);
    SetIntegerSlotValue(0x1a, m_figure.m_mark != 0);
    SetWideStringSlotValue(0x08, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_002", 0));
    SetWideStringSlotValue(0x09, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_003", 0));
    if (m_figure.m_id < 0) {
        return;
    }
    const void* pictures = Event::g_141581440->Func918AB0()->GetTable0();
    const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
    const void* skills = Event::g_141581440->Func918AB0()->GetTable2();
    if (pictures == nullptr || figures == nullptr || skills == nullptr) {
        return;
    }
    const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_figure.m_id));
    if (figure == nullptr) {
        return;
    }
    const TextTables* texts = static_cast<const TextTables*>(sub_140668cb0(g_1415681d0));
    const TtlPictureEntry* picture = sub_1408a6cc0(pictures, figure->m_picture);
    SetWideStringSlotValue(0x0a, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_000", 0));
    SetIntegerSlotValue(0x0b, 0);
    if (picture != nullptr) {
        SetWideStringSlotValue(0x0c, texts->GetCharaName(picture->m_character, picture->m_costume));
    }
    SetIntegerSlotValue(0x0d, figure->m_rank);
    SetIntegerSlotValue(0x02, sub_140920580(static_cast<unsigned short>(m_figure.m_id),
                                            static_cast<unsigned char>(m_figure.m_unk14)));
    if (m_figure.m_id == figure->m_id) {
        TtlFigureStats stats(static_cast<unsigned short>(m_figure.m_id), static_cast<unsigned char>(m_figure.m_level));
        stats.sub_1409212a0(m_figure.m_bonus);
        SetIntegerSlotValue(0x04, stats.m_values[0]);
        SetIntegerSlotValue(0x05, stats.m_values[1]);
        SetIntegerSlotValue(0x06, stats.m_values[2]);
        SetIntegerSlotValue(0x07, stats.m_values[3]);
        SetIntegerSlotValue(0x1c, sub_140920630(stats.m_unk10));
        SetIntegerSlotValue(0x1b, m_figure.m_bonus.GetTotal());
    }
    const TtlSkillEntry* skill = sub_1408a6dd0(skills, figure->m_skill, 0);
    SetWideStringSlotValue(0x0e, sub_140678c80(texts, figure->m_skill));
    if (skill != nullptr) {
        SetWideStringSlotValue(0x0f, sub_140618680(m_texts, skill->m_type + FIRST_SKILL_TEXT));
    }
    skill = sub_1408a6b30(skills, m_figure.m_skills[0], 0);
    SetWideStringSlotValue(0x10, texts->Find60(m_figure.m_skills[0]));
    if (skill != nullptr) {
        SetWideStringSlotValue(0x13, sub_140618680(m_texts, skill->m_type + FIRST_CUSTOM_SKILL_TEXT));
    } else {
        SetWideStringSlotValue(0x13, L"");
        SetWideStringSlotValue(0x10, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_02_007", 0));
    }
    skill = sub_1408a6b30(skills, m_figure.m_skills[1], 0);
    SetWideStringSlotValue(0x11, texts->Find60(m_figure.m_skills[1]));
    if (skill != nullptr) {
        SetWideStringSlotValue(0x14, sub_140618680(m_texts, skill->m_type + FIRST_CUSTOM_SKILL_TEXT));
    } else {
        SetWideStringSlotValue(0x14, L"");
        SetWideStringSlotValue(0x11, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_02_007", 0));
    }
    skill = sub_1408a6b30(skills, m_figure.m_skills[2], 0);
    SetWideStringSlotValue(0x12, texts->Find60(m_figure.m_skills[2]));
    if (skill != nullptr) {
        SetWideStringSlotValue(0x15, sub_140618680(m_texts, skill->m_type + FIRST_CUSTOM_SKILL_TEXT));
    } else {
        SetWideStringSlotValue(0x15, L"");
        SetWideStringSlotValue(0x12, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_02_007", 0));
    }
    SetIntegerSlotValue(0x16, figure->m_cost);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
