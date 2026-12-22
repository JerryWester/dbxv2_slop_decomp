#include "XG/Heap.h"
#include "Game/Menu/RecordStats.h"
#include "Game/Menu/RecordStatsData.h"
#include "Game/Menu/SearchSession.h"

// The texts are set with the SDK's out-of-line C-string assign.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
extern const char* g_record_stats_files_1414bcfa8[2];  // PLAYERDATA_RECORD.iggy, .iggytex

const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

RecordStats::RecordStats(const RecordStatsData* data)
    : OggyBaseSe(2, 26), m_data1f0(nullptr), m_page1f8(kPageNone), m_is_input_enabled1fc(0), m_is_own200(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_record_stats_files_1414bcfa8[i], 1, 1);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/record_text", 1);
    OggyBase::vf05();
    ClearTexts();
    if (data) {
        m_data1f0 = new (nullptr, -1, nullptr) RecordStatsData(*data);
        m_is_own200 = 0;
    } else {
        RecordStatsData own;
        sub_1406553e0(&own);
        {
            SessionLock lock;
            own.count480 = g_14158d110->value6a6c;
        }
        m_data1f0 = new (nullptr, -1, nullptr) RecordStatsData(own);
        m_is_own200 = 1;
    }
    SetMenuFlagMask(1, 1);
}

RecordStats::~RecordStats() {
    if (m_data1f0) {
        delete m_data1f0;
        m_data1f0 = nullptr;
    }
    ClearTexts();
}

void RecordStats::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (static_cast<int>(event->first_number) == 0) m_is_input_enabled1fc = 1;
}

void RecordStats::sub_1405c12c0() { SetIntegerSlotValue(1, 1); }

__forceinline void RecordStats::SetTexts() {
    if (m_data1f0) {
        switch (m_page1f8) {
        case kPageCounts:
            SetCounts(m_data1f0);
            break;
        case kPageBattles:
            sub_1405c1bd0(m_data1f0);
            break;
        }
    }
    SendTexts();
}

void RecordStats::sub_1405c12d0(int page) {
    m_page1f8 = page;
    if (IsSuspended()) {
        sub_14066dbd0(this);
        ReleaseUiMovie();
    } else {
        SetTexts();
    }
    m_is_input_enabled1fc = 0;
    SetMenuFlagMask(1, 0);
}

void RecordStats::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        OggyBase::vf08(0, -1, -1);
        sub_14066d890(this, 4, 0, 0);
        SetTexts();
    } else {
        OggyBase::vf09(elapsed);
    }
}

void RecordStats::ClearTexts() {
    for (int i = 0; i < kRowCount; ++i) {
        m_texts208[0][i].clear();
        m_texts208[1][i].clear();
    }
}

void RecordStats::SendTexts() {
    if (m_page1f8 == kPageNone) return;
    SetIntegerSlotValue(0, m_page1f8);
    for (int i = 0; i < kRowCount; ++i) {
        SetWideStringSlotValue(2 + i, m_texts208[0][i].c_str());
        SetWideStringSlotValue(2 + kRowCount + i, m_texts208[1][i].c_str());
    }
}

__forceinline void RecordStats::SetText(std::wstring& text, const wchar_t* key, int value) {
    wchar_t buffer[0x40] = {};
    const wchar_t* format = sub_14066d170(this, key, 0, 0);
    sub_1402ab5d0(buffer, 0x40, format, value);
    text = buffer;
}

__forceinline void RecordStats::SetText(std::wstring& text, const wchar_t* key, int first, int second) {
    wchar_t buffer[0x40] = {};
    const wchar_t* format = sub_14066d170(this, key, 0, 0);
    sub_1402ab5d0(buffer, 0x40, format, first, second);
    text = buffer;
}

void RecordStats::SetCounts(const RecordStatsData* data) {
    SetText(m_texts208[0][0], L"TRD_STR_02_001", data->count450);
    SetText(m_texts208[0][1], L"TRD_STR_02_001", data->count468);
    SetText(m_texts208[0][2], L"TRD_STR_02_001", data->count45c);
    {
        const int first = data->count454;
        const int second = data->count458;
        SetText(m_texts208[0][3], L"TRD_STR_02_008", first, second);
    }
    {
        const int first = data->count46c;
        const int second = data->count470;
        SetText(m_texts208[0][4], L"TRD_STR_02_008", first, second);
    }
    {
        const int first = data->count460;
        const int second = data->count464;
        SetText(m_texts208[0][5], L"TRD_STR_02_008", first, second);
    }
    SetText(m_texts208[0][6], L"TRD_STR_02_001", data->count474);
    SetText(m_texts208[0][7], L"TRD_STR_02_007", data->count424);
    SetText(m_texts208[1][0], L"TRD_STR_02_000", data->count484);
    SetText(m_texts208[1][1], L"TRD_STR_02_000", data->count490);
    SetText(m_texts208[1][2], L"TRD_STR_02_000", data->count494);
    SetText(m_texts208[1][3], L"TRD_STR_02_000", data->count498);
    SetText(m_texts208[1][4], L"TRD_STR_02_000", data->count49c);
    SetText(m_texts208[1][5], L"TRD_STR_02_000", data->count4a0);
}
}}}  // namespace XG::Game::Menu
