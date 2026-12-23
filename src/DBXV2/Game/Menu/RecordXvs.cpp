#include "XG/Heap.h"
#include "Game/Menu/RecordXvs.h"
#include "Game/Common/OggyLibraryBase.h"
#include "Eva/EmTexture.h"
#include "XG/OggyManager.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
extern void* g_1415681d0;  // menu service

// Names of the text tables.
void* sub_140668cb0(void* service);
const wchar_t* sub_140679150(void* names, int id);

const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

RecordXvs::RecordXvs()
    : OggyBaseSe(2, 14), m_unknown228(0), m_badge_counter2f0(0), m_unknown2f8(nullptr), m_profile300(nullptr),
      m_is_changed308(0), m_unknown30c(0), m_change_badge310(nullptr), m_library318(nullptr) {
    for (int i = 0; i < kStatCount; ++i) m_stats1f0[i] = 0;
    sub_1405c6a10();
    SetMenuFlagMask(1, 1);
    for (int i = 0; i < kBadgeCount; ++i) {
        m_badges230[i].texture = nullptr;
        m_badges230[i].previous = nullptr;
        m_badges230[i].id = 0;
        m_badges230[i].unknown14 = 0;
        m_badges230[i].unknown18 = 0;
    }
    m_library318 = new (nullptr, -1, nullptr) Common::OggyLibraryBase();
    m_library318->SetFiles("data/ui/iggy/CMN_XVS.iggy", "data/ui/iggy/CMN_XVS.iggytex", 1, 1);
    m_library318->RequestFiles();
    sub_140790710()->GetTextureSet(29)->SetCount(kBadgeCount);
    sub_140790710();
}

RecordXvs::~RecordXvs() {
    for (int i = 0; i < kBadgeCount; ++i) {
        if (m_badges230[i].previous) {
            m_badges230[i].previous->Release();
            m_badges230[i].previous = nullptr;
        }
        if (m_badges230[i].texture) {
            m_badges230[i].texture->Release();
            m_badges230[i].texture = nullptr;
        }
    }
    sub_14066dbd0(this);
    ReleaseUiMovie();
    if (m_library318) {
        delete m_library318;
        m_library318 = nullptr;
    }
}

void RecordXvs::sub_1405c6d00() {
    for (int i = 0; i < kBadgeCount; ++i) m_badges230[i].id = 0;
    SetIntegerSlotValue(0, 1);
}

void RecordXvs::sub_1405c6d20() {
    if (IsSuspended()) {
        sub_14066dbd0(this);
        ReleaseUiMovie();
    }
    m_unknown228 = 0;
    SetIntegerSlotValue(0, 0);
    SetMenuFlagMask(1, 0);
}

// Name number 0 is the text for a player without a title.
inline const wchar_t* GetTitleName(int id) {
    const wchar_t* name = sub_140679150(sub_140668cb0(g_1415681d0), 0);
    if (id >= 0) name = sub_140679150(sub_140668cb0(g_1415681d0), id);
    return name;
}

void RecordXvs::SetTitle(int id) {
    SetWideStringSlotValue(3, GetTitleName(id));
    m_profile300->title0dc = static_cast<short>(id);
    m_is_changed308 = 1;
}

void RecordXvs::SetSubTitle(int id) {
    SetWideStringSlotValue(4, GetTitleName(id));
    m_profile300->sub_title0de = static_cast<short>(id);
    m_is_changed308 = 1;
}

// Written out line by line: with a helper for the steps cl stops expanding MakeStatText one
// line too early.
void RecordXvs::MakeStatTexts() {
    if (m_stat_texts210.size() > 0) return;
    m_stat_texts210.reserve(kStatCount);
    m_stat_texts210.clear();
    {
        const int value = m_stats1f0[0];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[0], value, kFormatCount);
    }
    {
        const int value = m_stats1f0[1];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[1], value, kFormatCount);
    }
    {
        const int value = m_stats1f0[2];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[2], value, kFormat15);
    }
    {
        const int value = m_stats1f0[3];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[3], value, kFormatCount);
    }
    {
        const int value = m_stats1f0[4];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[4], value, kFormat11);
    }
    {
        const int value = m_stats1f0[5];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[5], value, kFormatCount);
    }
    {
        const int value = m_stats1f0[6];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[6], value, kFormatCount);
    }
    {
        const int value = m_stats1f0[7];
        m_stat_texts210.push_back(L"");
        MakeStatText(m_stat_texts210[7], value, kFormatCount);
    }
}

void RecordXvs::MakeStatText(std::wstring& text, int value, int format) {
    wchar_t buffer[0x40] = {};
    const wchar_t* format_text;
    switch (format) {
    case kFormatCount: format_text = sub_14066d170(this, L"TRD_STR_02_001", 0, 0); break;
    case kFormat15: format_text = sub_14066d170(this, L"TRD_STR_02_015", 0, 0); break;
    case kFormat11: format_text = sub_14066d170(this, L"TRD_STR_02_011", 0, 0); break;
    default: format_text = L"%d"; break;
    }
    sub_1402ab5d0(buffer, 0x40, format_text, value);
    text = buffer;
}
}}}  // namespace XG::Game::Menu
