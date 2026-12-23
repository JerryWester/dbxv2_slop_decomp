#include "XG/Heap.h"
#include "Game/Menu/RecordTop.h"
#include "Game/Menu/RecordChart.h"
#include "Game/Menu/RecordStatsData.h"
#include "Eva/EmShader.h"
#include "Eva/EmTexture.h"
#include "XG/OggyManager.h"
#include <cstring>
#include <cwchar>

// Some SDK header defines this as struct.
#undef interface

// Out of line in retail.
namespace std {
extern template vector<int>::~vector();
}

namespace XG { namespace Game { namespace Menu {
extern void* g_1415681d0;  // menu service

// Names of the text tables.
void* sub_140668cb0(void* service);
const wchar_t* sub_140678e00(void* names, int id);
const wchar_t* sub_140678f60(void* names, int kind, int id);

const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
void sub_1402ab850(char* output, int count, const wchar_t* text, int last_word);
const wchar_t* sub_140618df0(int id);  // image name of a mark
const Eva::EMB_HEADER* sub_1402cf600();     // archive with the mark images
int sub_140858a10(int kind, int unknown);   // mark of the player

RecordTop::~RecordTop() {
    if (m_chart2a0) {
        delete m_chart2a0;
        m_chart2a0 = nullptr;
    }
    for (int i = 0; i < kMarkCount; ++i) {
        if (m_marks2a8[i].previous) {
            m_marks2a8[i].previous->Release();
            m_marks2a8[i].previous = nullptr;
        }
        if (m_marks2a8[i].texture) {
            m_marks2a8[i].texture->Release();
            m_marks2a8[i].texture = nullptr;
        }
    }
}

void RecordTop::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (static_cast<int>(event->first_number) == 0) m_is_input_enabled1f4 = 1;
}

void RecordTop::vf11(Eva::EmDrawContext* context) {
    OggyBase::vf11(context);
    m_chart2a0->vf11(context);
}

void RecordTop::sub_1405c4840() {
    m_is_open1fc = 0;
    SetIntegerSlotValue(1, 1);
    m_chart2a0->sub_1405b2a10();
    for (int i = 0; i < kMarkCount; ++i) m_marks2a8[i].id = 0;
}

// Like EMB_HEADER::GetData and GetSize, but without a test of the table.
inline const void* GetImageData(const Eva::EMB_HEADER* archive, int index) {
    const Eva::EMB_ENTRY* entry = archive->GetEntries();
    if (index >= 0 && index < archive->count) {
        entry += index;
        if (entry->offset) return reinterpret_cast<const char*>(entry) + entry->offset;
    }
    return nullptr;
}
inline unsigned int GetImageSize(const Eva::EMB_HEADER* archive, int index) {
    const Eva::EMB_ENTRY* entries = archive->GetEntries();
    if (index < 0 || index >= archive->count) return 0;
    return entries[index].size;
}

void RecordTop::SetMark(int id, int index) {
    if (m_marks2a8[index].previous) {
        m_marks2a8[index].previous->Release();
        m_marks2a8[index].previous = nullptr;
    }
    if (!m_has_marks1f8) return;
    OggyTextureSet* textures = sub_140790710()->GetTextureSet(8);
    if (m_marks2a8[index].id == id) return;
    m_marks2a8[index].id = id;
    textures->SetTexture(index, nullptr, nullptr, 0, 0);
    if (m_marks2a8[index].texture) {
        m_marks2a8[index].previous = m_marks2a8[index].texture;
        m_marks2a8[index].texture = nullptr;
    }
    m_mark_names2f0[index] = id ? sub_140618df0(id) : L"";
    std::wstring& name = m_mark_names2f0[index];
    if (id) {
        const Eva::EMB_HEADER* archive = sub_1402cf600();
        std::string file;
        name += L".dds";
        int found = 0;
        for (int i = 0; i < archive->count; ++i) {
            char buffer[0x20];
            sub_1402ab850(buffer, sizeof(buffer), name.c_str(), 0);
            file = buffer;
            if (std::strcmp(archive->GetName(i), file.c_str()) == 0) {
                found = i;
                break;
            }
        }
        Eva::EmTextureDesc desc;
        desc.data = GetImageData(archive, found);
        desc.size = GetImageSize(archive, found);
        m_marks2a8[index].texture = Eva::EmTexture::Instantiate(desc);
        unsigned int width;
        unsigned int height = 0;
        m_marks2a8[index].texture->GetPixelSize(&width, &height);
        name += static_cast<wchar_t>(m_mark_counter358);
        textures->SetTexture(index, name.c_str(), m_marks2a8[index].texture->GetRawTexture(), width, height);
        ++m_mark_counter358;
    }
    Common::OggyUiNumberPrefix values[2];
    values[0].type = 6;
    values[0].wide_string = name.c_str();
    values[0].length = static_cast<int>(std::wcslen(name.c_str()));
    values[1].type = 4;
    values[1].number = index;
    m_ui40->interface->set_member(m_ui40, m_change_mark350, nullptr, 2, values);
}

// GUESS: number 0x41 of the first kind is the text for a player without a title.
inline const wchar_t* GetTitleName(int kind, int id) {
    const wchar_t* name = sub_140678f60(sub_140668cb0(g_1415681d0), 0, 0x41);
    if (id > 0) name = sub_140678f60(sub_140668cb0(g_1415681d0), kind, id);
    return name;
}

void RecordTop::SetTitles(short title, short sub_title) {
    SetWideStringSlotValue(6, GetTitleName(0, title));
    SetWideStringSlotValue(7, GetTitleName(1, sub_title));
    m_value35c = 1;
}

void RecordTop::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        OggyBase::vf08(0, -1, 8);
        sub_14066d890(this, 4, 0, 0);
        MakeStatTexts();
        SendTexts();
        m_chart2a0->sub_1405b2a70();
        m_change_mark350 = m_ui40->interface->lookup(m_ui40, "ChangeMark");
        for (int i = 0; i < kMarkCount; ++i) {
            const int mark = sub_140858a10(6 + i, 1);
            SetMark(mark, i);
        }
    } else {
        OggyBase::vf09(elapsed);
        m_chart2a0->vf09(elapsed);
    }
}

std::wstring RecordTop::GetSkillName(int id) {
    std::wstring name = L"MST_CMN_00_000";
    if (id >= 0) name = sub_140678e00(sub_140668cb0(g_1415681d0), id);
    return name;
}

__forceinline void RecordTop::SendLines(const std::vector<std::wstring>& lines) {
    for (unsigned int i = 0; i < kLineCount; ++i) {
        SetWideStringSlotValue(8 + i, i < lines.size() ? lines[i].c_str() : L"");
    }
}

void RecordTop::SendTexts() {
    if (m_page1f0 == kPageNone) return;
    SetIntegerSlotValue(0, m_page1f0);
    SetWideStringSlotValue(2, GetTitleName(0, m_values200[kValueTitle]));
    SetWideStringSlotValue(3, GetTitleName(1, m_values200[kValueSubTitle]));
    SetWideStringSlotValue(4, m_text218.c_str());
    SetWideStringSlotValue(5, m_text238.c_str());
    SetIntegerSlotValue(0x10, m_has_marks1f8 != 0);
    switch (m_page1f0) {
    case kPageEquipment:
        SendLines(m_equipment258);
        break;
    case kPageSkills:
        SendLines(m_skills270);
        break;
    case kPageStats:
        SendLines(m_stats288);
        break;
    }
}

void RecordTop::SetEquipment(const RecordEquipment* equipment) {
    m_equipment258.reserve(12);
    m_equipment258.clear();
    m_equipment258.push_back(sub_1405c4ff0(0, equipment->values0c[0]));
    m_equipment258.push_back(sub_1405c4ff0(1, equipment->values0c[1]));
    m_equipment258.push_back(sub_1405c4ff0(2, equipment->values0c[2]));
    m_equipment258.push_back(sub_1405c4ff0(3, equipment->values0c[3]));
    m_equipment258.push_back(sub_1405c4ff0(4, equipment->values0c[4]));
    m_equipment258.push_back(sub_1405c4ff0(6, equipment->value58));
    m_equipment258.push_back(sub_1405c4ff0(5, equipment->values0c[5]));
}

__forceinline void SetRankText(std::wstring& text, int rank) {
    if (rank >= 0) {
        wchar_t buffer[0x40] = {};
        sub_1402ab5d0(buffer, 0x40, L"%d", rank + 1);
        text = buffer;
    } else {
        text = L"TRD_STR_10_000";
    }
}

inline unsigned int LimitCount(unsigned int count) { return count > 50000 ? 50000 : count; }

void RecordTop::SetStats(const RecordStatsData* stats) {
    m_values200.resize(kValueNum);
    std::vector<int>& values = m_values200;
    values[kValueTitle] = stats->title3d8;
    values[kValueSubTitle] = stats->sub_title3da;
    SetRankText(m_text218, stats->rank3d4);
    SetRankText(m_text238, stats->rank3d0);
    values[kValueCount] = LimitCount(stats->count450 + stats->count45c + stats->count468);
    values[kValueFirst] = LimitCount(stats->count454 + stats->count460 + stats->count46c);
    values[kValueSecond] = LimitCount(stats->count458 + stats->count464 + stats->count470);
    values[kValuePercent5] = stats->count44c;
    values[kValuePercent6] = stats->count488;
    values[kValuePercent7] = stats->count48c;
    values[kValue8] = stats->count420;
}

inline unsigned int LimitPercent(unsigned int value) { return value > 100 ? 100 : value; }

void RecordTop::MakeStatTexts() {
    if (m_stats288.size() > 0) return;
    m_stats288.reserve(kLineCount);
    m_stats288.clear();
    {
        const unsigned int value = m_values200[kValueCount];
        m_stats288.push_back(L"");
        std::wstring& text = m_stats288[0];
        wchar_t buffer[0x40] = {};
        const wchar_t* format = sub_14066d170(this, L"TRD_STR_02_001", 0, 0);
        sub_1402ab5d0(buffer, 0x40, format, value);
        text = buffer;
    }
    {
        const unsigned int first = m_values200[kValueFirst];
        const unsigned int second = m_values200[kValueSecond];
        m_stats288.push_back(L"");
        std::wstring& text = m_stats288[1];
        wchar_t buffer[0x40] = {};
        const wchar_t* format = sub_14066d170(this, L"TRD_STR_02_008", 0, 0);
        sub_1402ab5d0(buffer, 0x40, format, first, second);
        text = buffer;
    }
    {
        const unsigned int value = LimitPercent(m_values200[kValuePercent5]);
        m_stats288.push_back(L"");
        std::wstring& text = m_stats288[2];
        wchar_t buffer[0x40] = {};
        const wchar_t* format = sub_14066d170(this, L"TRD_STR_02_000", 0, 0);
        sub_1402ab5d0(buffer, 0x40, format, value);
        text = buffer;
    }
    {
        const unsigned int value = LimitPercent(m_values200[kValuePercent6]);
        m_stats288.push_back(L"");
        std::wstring& text = m_stats288[3];
        wchar_t buffer[0x40] = {};
        const wchar_t* format = sub_14066d170(this, L"TRD_STR_02_000", 0, 0);
        sub_1402ab5d0(buffer, 0x40, format, value);
        text = buffer;
    }
    {
        const unsigned int value = LimitPercent(m_values200[kValuePercent7]);
        m_stats288.push_back(L"");
        std::wstring& text = m_stats288[4];
        wchar_t buffer[0x40] = {};
        const wchar_t* format = sub_14066d170(this, L"TRD_STR_02_000", 0, 0);
        sub_1402ab5d0(buffer, 0x40, format, value);
        text = buffer;
    }
    {
        const unsigned int value = m_values200[kValue8];
        m_stats288.push_back(L"");
        std::wstring& text = m_stats288[5];
        wchar_t buffer[0x40] = {};
        const wchar_t* format = sub_14066d170(this, L"TRD_STR_02_001", 0, 0);
        sub_1402ab5d0(buffer, 0x40, format, value);
        text = buffer;
    }
}

void RecordTop::SetSkills(const RecordSkills* skills) {
    m_skills270.reserve(9);
    m_skills270.clear();
    m_skills270.push_back(GetSkillName(skills->values00[1]));
    m_skills270.push_back(GetSkillName(skills->values00[0]));
    m_skills270.push_back(GetSkillName(skills->values00[2]));
    m_skills270.push_back(GetSkillName(skills->values00[3]));
    m_skills270.push_back(GetSkillName(skills->values00[5]));
    m_skills270.push_back(GetSkillName(skills->values00[4]));
    m_skills270.push_back(GetSkillName(skills->values00[8]));
    m_skills270.push_back(GetSkillName(skills->values00[6]));
}
}}}  // namespace XG::Game::Menu
