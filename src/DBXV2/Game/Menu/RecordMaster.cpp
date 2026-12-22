#include "XG/Heap.h"
#include "Game/Menu/RecordMaster.h"
#include "Game/Menu/TrainingGauge.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
extern void* g_1415681d0;  // menu service

// Names of the text tables.
void* sub_140668cb0(void* service);
const wchar_t* sub_140678360(void* names, int chara, int costume);
const wchar_t* sub_1406786f0(void* names, const wchar_t* key);

const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

// Texture state helpers: readiness, set-up, and the texture name of a character.
int sub_1401db030(const FesReceptionState* state);
void sub_14068e650(FesReceptionState* state, int first, int second);
void sub_14068d560(FesReceptionState* state, std::wstring* name, int kind, int character,
                   const void* unused20, int costume, const void* unused30);

// GUESS: names. The masters are numbered from zero.
struct MasterId {
    explicit MasterId(int index) : value(static_cast<unsigned char>(index)) {}
    const char* sub_1404c03d0() const;  // character code
    unsigned char value;
};
unsigned int sub_1404c0490();           // number of masters
int sub_140290000(const char* code);    // character code to id

// GUESS: names. Quest list of the game data.
struct RecordQuest {
    unsigned char unknown00[0x14];
    int kind14;
};
struct RecordQuestTable {
    int sub_140808e30(int type);                                     // number of quests
    const RecordQuest* sub_140809060(int type, int master, int index);
};
struct RecordGameData {
    unsigned char unknown000[0x928];
    RecordQuestTable* quests928;
};
extern RecordGameData* g_1415681b8;

// Movie slots; the ranges have one slot for each row.
enum {
    kSlotCursor = 0,
    kSlotLast = 1,
    kSlotState = 2,
    kSlotName = 14,
    kSlotChara = 26,
    kSlotImage = 38,
    kSlotLevel = 50,
    kSlotSecondLevel = 62,
    kSlotComplete = 74,
    kSlotQuest = 86,             // four for each row
    kSlotAnimation = 0x86,
    kSlotPercent = 0x87,
    kSlotPercentText = 0x88,
    kSlotCaption = 0x89,
    kSlotScroll = 0x8a,
};

inline int GetPercent(int value, float total) { return static_cast<int>(value / total * 100.0f); }

RecordMaster::~RecordMaster() {
    SetUiSlot20(0, 4);
    ReleaseUiMovie();
    ClearTexts();
    if (m_gauge1f0) {
        delete m_gauge1f0;
        m_gauge1f0 = nullptr;
    }
}

void RecordMaster::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_input_enabled7a8 = 1;
        break;
    case 1:
        m_first298 = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
        SendTexts();
        break;
    }
}

void RecordMaster::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    m_gauge1f0->vf11(context);
}

void RecordMaster::sub_1405bfd40() {
    SetIntegerSlotValue(kSlotAnimation, 2);
    m_gauge1f0->sub_14060dbb0();
}

void RecordMaster::sub_1405bfd70() {
    if (IsSuspended()) {
        sub_14066dbd0(this);
        ReleaseUiMovie();
    }
    SetIntegerSlotValue(kSlotScroll, m_first298 / 6);
    SetMenuFlagMask(1, 0);
    m_input_enabled7a8 = 0;
    SetIntegerSlotValue(kSlotAnimation, 1);
    m_gauge1f0->SetLevel(6 - m_data29c.training_steps504, m_data29c.training_points4fc);
}

void RecordMaster::vf09(float elapsed) {
    if (m_gauge1f0) m_gauge1f0->vf09(elapsed);
    if (IsSuspended()) return;
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        if (!sub_1401db030(&m_images1f8)) return;
        if (m_gauge1f0 && !m_gauge1f0->vf07()) return;
        sub_14066d890(this, 4, 0, 0);
        sub_14068e650(&m_images1f8, 1, 0);
        OggyBase::vf08(0, -1, 1);
        sub_1405bfd70();
        SendTexts();
    }
    OggyBase::vf09(elapsed);
}

inline int RecordMaster::GetMasterChara(int index) {
    int chara = -1;
    if (index >= 0) {
        for (unsigned int i = 0; i < sub_1404c0490(); ++i) {
            if (i < sub_1404c0490() && i == index) chara = sub_140290000(MasterId(i).sub_1404c03d0());
        }
    }
    return chara;
}

inline void RecordMaster::SendEmptyRow(int row) {
    SetWideStringSlotValue(kSlotName + row, m_names7b0[row].c_str());
    SetIntegerSlotValue(kSlotChara + row, -1);
    sub_14068d560(&m_images1f8, &m_image_names930[row], 0, -1, nullptr, 0, nullptr);
    SetWideStringSlotValue(kSlotImage + row, m_image_names930[row].c_str());
}

void RecordMaster::SendTexts() {
    const short current = m_data29c.master500;
    SetIntegerSlotValue(kSlotCursor, -1);
    int count = sub_1404c0490();
    SetIntegerSlotValue(kSlotLast, count - 1);
    const int first = m_first298;
    count -= first;

    int row = 0;
    for (; row < count; ++row) {
        if (row >= kRowCount) break;
        const int index = first + row;
        if (current == index) SetIntegerSlotValue(kSlotCursor, row);
        if (static_cast<unsigned int>(index) <= RecordStatsData::kLastMaster) {
            if (m_data29c.masters000[index].sub_140726220() && sub_1405c0f60(index)) {
                if (index < 25) {
                    SetIntegerSlotValue(kSlotState + row, 1);
                } else {
                    SetIntegerSlotValue(kSlotState + row, 2);
                }
            } else {
                if (index < 25) {
                    SetIntegerSlotValue(kSlotState + row, -1);
                } else {
                    SetIntegerSlotValue(kSlotState + row, -3);
                }
            }
        } else {
            SetIntegerSlotValue(kSlotState + row, -2);
        }
    }
    for (; row < kRowCount; ++row) SetIntegerSlotValue(kSlotState + row, -2);

    {
        // Masters that are not shown in their first costume.
        const struct {
            int master;
            int costume;
        } costumes[] = {{17, 1}, {24, 1}, {7, 3}};
        for (row = 0; row < count; ++row) {
            if (row >= kRowCount) break;
            const int index = first + row;
            if (static_cast<unsigned int>(index) <= RecordStatsData::kLastMaster) {
                if (m_data29c.masters000[index].sub_140726220() && sub_1405c0f60(index)) {
                    m_names7b0[row] = GetMasterName(index);
                } else {
                    m_names7b0[row] = L"\uff1f\uff1f\uff1f";
                }
                const int chara = GetMasterChara(index);
                SetWideStringSlotValue(kSlotName + row, m_names7b0[row].c_str());
                SetIntegerSlotValue(kSlotChara + row, chara);
                int costume = 0;
                for (unsigned int i = 0; i < 3; ++i) {
                    if (costumes[i].master == index) {
                        costume = costumes[i].costume;
                        break;
                    }
                }
                sub_14068d560(&m_images1f8, &m_image_names930[row], 0, chara, nullptr, costume, nullptr);
                SetWideStringSlotValue(kSlotImage + row, m_image_names930[row].c_str());
            } else {
                SendEmptyRow(row);
            }
        }
        for (; row < kRowCount; ++row) SendEmptyRow(row);
    }

    for (row = 0; row < count; ++row) {
        if (row >= kRowCount) break;
        const int index = first + row;
        int level = 0;
        int second_level = 0;
        if (static_cast<unsigned int>(index) <= RecordStatsData::kLastMaster) {
            const RecordMasterProgress& master = m_data29c.masters000[index];
            level = GetPercent(master.sub_140726d60(), 100.0f) + 1;
            if (level > 100 && master.sub_1407229a0()) {
                second_level = GetPercent(master.sub_1407229b0(), 40.0f) + 1;
            }
        }
        SetIntegerSlotValue(kSlotLevel + row, level);
        SetIntegerSlotValue(kSlotSecondLevel + row, second_level);
    }
    for (; row < kRowCount; ++row) {
        SetIntegerSlotValue(kSlotLevel + row, 0);
        SetIntegerSlotValue(kSlotSecondLevel + row, 0);
    }

    {
        std::vector<int> quests;
        for (row = 0; row < count; ++row) {
            if (row >= kRowCount) break;
            const int index = first + row;
            if (static_cast<unsigned int>(index) <= RecordStatsData::kLastMaster) {
                GetQuests(quests, index);
                int open = 0;
                for (int i = 0; i < kQuestCount; ++i) {
                    const int state = m_data29c.masters000[index].sub_140726f00(quests[i] % 5);
                    SetIntegerSlotValue(kSlotQuest + row * kQuestCount + i, state);
                    if (state <= 0) ++open;
                }
                if (open > 0) {
                    SetIntegerSlotValue(kSlotComplete + row, 0);
                } else {
                    SetIntegerSlotValue(kSlotComplete + row, 1);
                }
            } else {
                for (int i = 0; i < kQuestCount; ++i) {
                    SetIntegerSlotValue(kSlotQuest + row * kQuestCount + i, 0);
                }
                SetIntegerSlotValue(kSlotComplete + row, 0);
            }
        }
        for (; row < kRowCount; ++row) {
            for (int i = 0; i < kQuestCount; ++i) {
                SetIntegerSlotValue(kSlotQuest + row * kQuestCount + i, 0);
            }
            SetIntegerSlotValue(kSlotComplete + row, 0);
        }
    }

    SetIntegerSlotValue(kSlotPercent, GetClearedPercent());
    m_textab0 = sub_14066d170(this, L"TRD_STR_02_000", 0, 0);
    wchar_t buffer[0x80];
    const wchar_t* format = m_textab0.c_str();
    sub_1402ab5d0(buffer, 0x80, format, GetClearedPercent());
    m_textab0 = buffer;
    SetWideStringSlotValue(kSlotPercentText, m_textab0.c_str());
    SetWideStringSlotValue(kSlotCaption, sub_14066d170(this, L"TRD_STR_01_058", 0, 0));
}

// Retail calls it from SendTexts; v141 would inline it there.
__declspec(noinline) const wchar_t* RecordMaster::GetMasterName(int index) {
    const wchar_t* name = L"\uff1f\uff1f\uff1f";
    if (index < 0) return name;
    for (unsigned int i = 0; i < sub_1404c0490(); ++i) {
        if (i < sub_1404c0490() && i == index) {
            if (index == 17) {
                name = sub_1406786f0(sub_140668cb0(g_1415681d0), L"chara_MST_000");
            } else {
                void* service = g_1415681d0;
                const int chara = sub_140290000(MasterId(i).sub_1404c03d0());
                name = sub_140678360(sub_140668cb0(service), chara, 0);
            }
            break;
        }
    }
    return name;
}

void RecordMaster::GetQuests(std::vector<int>& quests, int master) {
    quests.clear();
    RecordGameData* data = g_1415681b8;
    const int count = data->quests928->sub_140808e30(3);
    for (int i = 0; i < count; ++i) {
        if (data->quests928->sub_140809060(3, master, i)->kind14 != 0x12) quests.push_back(i);
    }
    if (quests.size() != kQuestCount) {
        for (int i = 0; i < kQuestCount; ++i) quests.push_back(0);
    }
}

int RecordMaster::GetClearedPercent() {
    int cleared = 0;
    std::vector<int> quests;
    for (int i = 0; i < 25; ++i) {
        GetQuests(quests, i);
        for (int j = 0; j < quests.size(); ++j) {
            if (m_data29c.masters000[i].sub_140726f00(quests[j] % 5)) ++cleared;
        }
    }
    return GetPercent(cleared, 100.0f);
}

void RecordMaster::ClearTexts() {
    for (int i = 0; i < kRowCount; ++i) {
        m_image_names930[i].clear();
        m_names7b0[i].clear();
    }
}
}}}  // namespace XG::Game::Menu
