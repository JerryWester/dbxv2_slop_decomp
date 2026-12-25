#include "XG/Heap.h"
#include "Game/Menu/TtlMenuDetailCompWindow.h"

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
    unsigned char m_unk00[0x0c];
    int m_type;
};
const TtlFigureEntry* sub_1408a6c30(const void* table, unsigned short id);
const TtlPictureEntry* sub_1408a6cc0(const void* table, unsigned short picture);
const TtlSkillEntry* sub_1408a6dd0(const void* table, int skill, int unknown);

// The values of a figure on a level. GUESS: names.
struct TtlFigureStats {
    TtlFigureStats(unsigned short id, unsigned char level);  // 0x1409210f0
    void sub_1409212a0(TtlFigureBonus bonus);  // adds the bonus

    int m_values[4];
    unsigned char m_unk10;
};
unsigned char sub_140920630(unsigned char value);

namespace {

enum {
    PICTURES = 12,           // kind of the pictures and their set in the movie
    PICTURE_NAME = 9,
    FIRST_SPECIAL = 800,     // GUESS: these figures have their own numbers
    END_SPECIAL = 1024,
    FIRST_SKILL_TEXT = 14,
};

// Slots of the movie; those of the second figure follow at 0x15.
enum {
    SLOT_COMMAND = 0,
    SLOT_TITLE = 1,
    SLOT_GUIDE = 2,
};

const char* s_member_names[1] = {"SetFigureImage"};
const char* s_files[2] = {"data/ui/iggy/ttl/DETAILS_COMP.iggy", "data/ui/iggy/ttl/DETAILS_COMP.iggytex"};

inline const wchar_t* GetNumberText(int id) {
    return sub_140668d10(g_1415681d0, id < FIRST_SPECIAL ? L"TTL_MNU_FIG_01_003" : L"TTL_MNU_FIG_01_006", 0);
}

inline int GetNumber(int id) {
    return id + (id >= FIRST_SPECIAL && id < END_SPECIAL ? 1 - FIRST_SPECIAL : 1);
}

}  // namespace

TtlMenuDetailCompWindow::TtlMenuDetailCompWindow()
    : OggyBaseSe(2, 0x28), m_state(kStateNone), m_pictures(nullptr), m_texts(nullptr), m_is_second_changed(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, s_files[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
    SetMenuFlagMask(1, 1);
    m_procs[kStateNone] = &TtlMenuDetailCompWindow::ProcNone;
    m_procs[kStateStart] = &TtlMenuDetailCompWindow::ProcStart;
    m_procs[kStateMain] = &TtlMenuDetailCompWindow::ProcMain;
    m_procs[kStateLoad] = &TtlMenuDetailCompWindow::ProcLoad;
    m_procs[kStateShow] = &TtlMenuDetailCompWindow::ProcShow;
    m_procs[kStateEnd] = &TtlMenuDetailCompWindow::ProcEnd;
    m_texts = new (nullptr, -1, nullptr) TtlMenuTexts(0x20, 4, 1.0f, 0);
    m_state = kStateNone;
}

inline TtlMenuDetailCompWindow::~TtlMenuDetailCompWindow() {
    if (m_pictures != nullptr) {
        delete m_pictures;
        m_pictures = nullptr;
    }
    if (m_texts != nullptr) {
        delete m_texts;
        m_texts = nullptr;
    }
    OggyBase::vf04();
    std::memset(m_members1f0, 0, sizeof(m_members1f0));
}

void TtlMenuDetailCompWindow::sub_1408aa7a0() {
    SetIntegerSlotValue(SLOT_COMMAND, 2);
}

void TtlMenuDetailCompWindow::sub_1408aa7b0() {
    SetIntegerSlotValue(SLOT_COMMAND, 3);
}

void TtlMenuDetailCompWindow::Open(const TtlFigureDetail& first, const TtlFigureDetail& second) {
    SetMenuFlagMask(2, 0);
    SetMenuFlagMask(1, 0);
    m_first = first;
    m_second = second;
    UpdateTexts();
    int command = 1;
    if (m_state == kStateNone) {
        RequestPictures();
        m_state = kStateStart;
        SetWideStringSlotValue(SLOT_TITLE, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_002", 0));
        SetWideStringSlotValue(SLOT_GUIDE, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_02_004", 0));
        command = 0;
    }
    SetIntegerSlotValue(SLOT_COMMAND, command);
}

void TtlMenuDetailCompWindow::vf09(float elapsed) {
    if ((this->*m_procs[m_state])(elapsed) == 0) {
        OggyBase::vf09(elapsed);
    }
}

int TtlMenuDetailCompWindow::ProcStart(float) {
    if (!OggyBase::vf07()) {
        return 1;
    }
    if (m_pictures != nullptr && !sub_1401db030(m_pictures)) {
        return 1;
    }
    OggyBase::vf08(0, -1, PICTURES);
    m_members1f0[0] = m_ui40->interface->lookup(m_ui40, s_member_names[0]);
    m_pictures->Register(PICTURES, nullptr);
    m_pictures->GetTextureName(&m_picture_name, PICTURE_NAME, -1, nullptr, 0, nullptr);
    // As ShowPictures, which ProcLoad calls; the game has it in place here.
    if (m_ui40 != nullptr) {
        OggyDataValues values(2);
        values.SetWideString(0, nullptr);
        values.SetWideString(1, nullptr);
        std::wstring second;
        if (m_pictures != nullptr) {
            if (!m_picture_name.empty()) {
                values.SetWideString(0, m_picture_name.c_str());
            } else {
                values.SetWideString(0, nullptr);
            }
            m_pictures->GetTextureName(&second, PICTURE_NAME, 0, nullptr, 0, nullptr);
            if (!second.empty()) {
                values.SetWideString(1, second.c_str());
            } else {
                values.SetWideString(1, nullptr);
            }
        }
        m_ui40->interface->set_member(m_ui40, m_members1f0[0], nullptr, values.GetCount(), values.GetData());
    }
    m_state = kStateMain;
    return 0;
}

int TtlMenuDetailCompWindow::ProcShow(float) {
    SetMenuFlagMask(1, 1);
    m_state = kStateEnd;
    return 0;
}

// Loads the picture of the second figure when it was changed.
int TtlMenuDetailCompWindow::ProcMain(float) {
    if (m_is_second_changed) {
        if (m_second.IsHidden()) {
            RequestPictures();
        } else if (m_second.m_id >= 0) {
            const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
            if (figures != nullptr) {
                int picture = m_second.m_id + 0x66;
                const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_second.m_id));
                if (figure != nullptr && 0 < figure->m_picture) {
                    picture = figure->m_picture;
                }
                m_pictures->RequestTextures(PICTURES, picture);
            }
        }
        m_is_second_changed = 0;
        m_state = kStateLoad;
    }
    return 0;
}

int TtlMenuDetailCompWindow::ProcLoad(float) {
    if (m_pictures != nullptr && !sub_1401db030(m_pictures)) {
        return 1;
    }
    if (m_pictures != nullptr) {
        if (m_second.IsHidden()) {
            m_pictures->Register(PICTURES, nullptr);
            m_pictures->GetTextureName(&m_picture_name, PICTURE_NAME, -1, nullptr, 0, nullptr);
        } else {
            m_pictures->ReplaceFigure(PICTURES);
        }
    }
    ShowPictures();
    m_state = kStateMain;
    return 0;
}

// Without a second figure both pictures are the one of the first.
void TtlMenuDetailCompWindow::RequestPictures() {
    int first = m_first.m_id;
    if (first < 0) {
        return;
    }
    first += 0x66;
    const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
    if (figures != nullptr) {
        const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_first.m_id));
        if (figure != nullptr && 0 < figure->m_picture) {
            first = figure->m_picture;
        }
        if (m_pictures != nullptr) {
            delete m_pictures;
            m_pictures = nullptr;
        }
        m_pictures = new (nullptr, -1, nullptr) FesReceptionState();
        if (m_second.m_id >= 0) {
            figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_second.m_id));
            if (figure != nullptr && 0 < figure->m_picture) {
                m_pictures->RequestTextures(PICTURES, first, figure->m_picture);
            } else {
                m_pictures->RequestTextures(PICTURES, first, first);
            }
        } else {
            m_pictures->RequestTextures(PICTURES, first, first);
        }
    }
    m_state = kStateLoad;
}

void TtlMenuDetailCompWindow::UpdateTexts() {
    const void* pictures = Event::g_141581440->Func918AB0()->GetTable0();
    const void* figures = Event::g_141581440->Func918AB0()->GetTable1();
    const void* skills = Event::g_141581440->Func918AB0()->GetTable2();
    if (pictures == nullptr || figures == nullptr || skills == nullptr) {
        return;
    }
    SetIntegerSlotValue(0x03, m_first.m_level);
    SetIntegerSlotValue(0x04, m_first.m_unk08);
    SetIntegerSlotValue(0x15, m_second.m_level);
    SetIntegerSlotValue(0x16, m_second.m_unk08);
    {
        const int id = m_first.m_id;
        SetWideStringSlotValue(0x10, GetNumberText(id));
        SetIntegerSlotValue(0x11, GetNumber(id));
    }
    {
        const int id = m_second.m_id;
        SetWideStringSlotValue(0x23, GetNumberText(id));
        SetIntegerSlotValue(0x24, GetNumber(id));
    }
    SetIntegerSlotValue(0x12, m_first.m_mark != 0);
    SetIntegerSlotValue(0x25, m_second.m_mark != 0);
    if (m_first.m_id >= 0) {
        const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_first.m_id));
        if (figure != nullptr) {
            const TextTables* texts = static_cast<const TextTables*>(sub_140668cb0(g_1415681d0));
            const TtlPictureEntry* picture = sub_1408a6cc0(pictures, figure->m_picture);
            SetWideStringSlotValue(0x09, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_000", 0));
            SetIntegerSlotValue(0x0a, 0);
            if (picture != nullptr) {
                SetWideStringSlotValue(0x0b, texts->GetCharaName(picture->m_character, picture->m_costume));
            }
            SetIntegerSlotValue(0x0c, figure->m_rank);
            if (m_first.m_id == figure->m_id) {
                TtlFigureStats stats(static_cast<unsigned short>(m_first.m_id),
                                     static_cast<unsigned char>(m_first.m_level));
                stats.sub_1409212a0(m_first.m_bonus);
                SetIntegerSlotValue(0x05, stats.m_values[0]);
                SetIntegerSlotValue(0x06, stats.m_values[1]);
                SetIntegerSlotValue(0x07, stats.m_values[2]);
                SetIntegerSlotValue(0x08, stats.m_values[3]);
                SetIntegerSlotValue(0x14, sub_140920630(stats.m_unk10));
                SetIntegerSlotValue(0x13, m_first.m_bonus.GetTotal());
            }
            const TtlSkillEntry* skill = sub_1408a6dd0(skills, figure->m_skill, 0);
            SetWideStringSlotValue(0x0d, sub_140678c80(texts, figure->m_skill));
            if (skill != nullptr) {
                SetWideStringSlotValue(0x0e, sub_140618680(m_texts, skill->m_type + FIRST_SKILL_TEXT));
            }
            SetIntegerSlotValue(0x0f, figure->m_cost);
        }
    }
    if (m_second.m_id >= 0) {
        const TtlFigureEntry* figure = sub_1408a6c30(figures, static_cast<unsigned short>(m_second.m_id));
        if (figure != nullptr) {
            const TextTables* texts = static_cast<const TextTables*>(sub_140668cb0(g_1415681d0));
            const TtlPictureEntry* picture = sub_1408a6cc0(pictures, figure->m_picture);
            SetWideStringSlotValue(0x1b, sub_140668d10(g_1415681d0, L"TTL_MNU_FIG_00_000", 0));
            SetIntegerSlotValue(0x1c, 0);
            if (picture != nullptr) {
                if (!m_second.m_is_hidden) {
                    SetWideStringSlotValue(0x1d, texts->GetCharaName(picture->m_character, picture->m_costume));
                } else {
                    SetWideStringSlotValue(0x1d, sub_140668d10(g_1415681d0, L"TTL_MNU_FCUS_07_004", 0));
                }
            }
            SetIntegerSlotValue(0x1e, figure->m_rank);
            if (m_second.m_id == figure->m_id) {
                TtlFigureStats stats(static_cast<unsigned short>(m_second.m_id),
                                     static_cast<unsigned char>(m_second.m_level));
                stats.sub_1409212a0(m_second.m_bonus);
                SetIntegerSlotValue(0x17, stats.m_values[0]);
                SetIntegerSlotValue(0x18, stats.m_values[1]);
                SetIntegerSlotValue(0x19, stats.m_values[2]);
                SetIntegerSlotValue(0x1a, stats.m_values[3]);
                SetIntegerSlotValue(0x27, sub_140920630(stats.m_unk10));
                SetIntegerSlotValue(0x26, m_second.m_bonus.GetTotal());
            }
            const TtlSkillEntry* skill = sub_1408a6dd0(skills, figure->m_skill, 0);
            SetWideStringSlotValue(0x1f, sub_140678c80(texts, figure->m_skill));
            if (skill != nullptr) {
                SetWideStringSlotValue(0x20, sub_140618680(m_texts, skill->m_type + FIRST_SKILL_TEXT));
            }
            SetIntegerSlotValue(0x21, figure->m_cost);
        }
    }
    SetIntegerSlotValue(0x22, m_second.m_is_hidden != 0);
}

// Gives the movie the names of the pictures.
void TtlMenuDetailCompWindow::ShowPictures() {
    if (m_ui40 == nullptr) {
        return;
    }
    OggyDataValues values(2);
    values.SetWideString(0, nullptr);
    values.SetWideString(1, nullptr);
    std::wstring second;
    if (m_pictures != nullptr) {
        if (!m_picture_name.empty()) {
            values.SetWideString(0, m_picture_name.c_str());
        } else {
            values.SetWideString(0, nullptr);
        }
        m_pictures->GetTextureName(&second, PICTURE_NAME, 0, nullptr, 0, nullptr);
        if (!second.empty()) {
            values.SetWideString(1, second.c_str());
        } else {
            values.SetWideString(1, nullptr);
        }
    }
    m_ui40->interface->set_member(m_ui40, m_members1f0[0], nullptr, values.GetCount(), values.GetData());
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
