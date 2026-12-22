#include "XG/Heap.h"
#include <cwchar>
#include "Game/Menu/RecordTenkaichi.h"
#include "Game/Common/OggyLibraryBase.h"

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG { namespace Game { namespace Menu {
extern const char* g_record_tenkaichi_files_1414bcfc8[2];  // movie and textures of the page

const wchar_t* sub_14066d170(OggyBase* menu, const wchar_t* key, int first, int second);
void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);

// GUESS: names. Unpacked result of one tournament.
struct RecordTournamentResult {
    explicit RecordTournamentResult(const RecordTournament& packed);  // 0x14071eae0
    int place;
    int state;                 // see State
    int is_special;            // has a fixed name instead of a number
    unsigned short number;
};
enum State { kStatePlaced = 0, kStateFinal = 1, kStateOpen = 2 };

RecordTenkaichi::RecordTenkaichi(const RecordStatsData* data, const RecordPlayerInfo*)
    : OggyBaseSe(2, 29), m_library1f0(nullptr), m_input_enabled700(0), m_first9e8(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_record_tenkaichi_files_1414bcfc8[i], 1, 1);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/record_text", 1);
    OggyBase::vf05();
    m_library1f0 = new (nullptr, -1, nullptr) Common::OggyLibraryBase();
    m_library1f0->SetFiles("data/ui/iggy/TENKAICHI_ICON.iggy", "data/ui/iggy/TENKAICHI_ICON.iggytex", 1, 0);
    m_library1f0->RequestFiles();
    RecordTenkaichi::vf03();
    m_data1f8 = *data;
}

RecordTenkaichi::~RecordTenkaichi() {
    RecordTenkaichi::vf03();
    sub_14066dbd0(this);
    ReleaseUiMovie();
    if (m_library1f0) {
        delete m_library1f0;
        m_library1f0 = nullptr;
    }
}

void RecordTenkaichi::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    switch (static_cast<int>(event->first_number)) {
    case 0:
        m_input_enabled700 = 1;
        break;
    case 1:
        m_first9e8 = static_cast<int>(reinterpret_cast<const EventNumbersPrefix*>(event)->second_number);
        SetTexts(&m_data1f8);
        SendTexts();
        break;
    }
}

void RecordTenkaichi::vf03() {
    m_title708.clear();
    m_caption728.clear();
    m_count748.clear();
    for (int i = 0; i < kRowCount; ++i) {
        m_names768[i].clear();
        m_places8a8[i].clear();
    }
    m_first9e8 = 0;
}

void RecordTenkaichi::SetText(std::wstring& text, int value, const wchar_t* format) {
    wchar_t buffer[0x40] = {};
    sub_1402ab5d0(buffer, 0x40, format, value);
    text = buffer;
}

void RecordTenkaichi::sub_1405c3be0() {
    SetIntegerSlotValue(26, 1);
    if (!m_input_enabled700) SetMenuFlagMask(1, 1);
}

void RecordTenkaichi::sub_1405c3c20() {
    if (IsSuspended()) {
        sub_14066dbd0(this);
        ReleaseUiMovie();
    }
    m_input_enabled700 = 0;
    SetMenuFlagMask(1, 0);
    SetIntegerSlotValue(25, 1);
}

void RecordTenkaichi::SetTexts(const RecordStatsData* data) {
    m_title708.assign(sub_14066d170(this, L"TBD_STR_02_000", 0, 0));
    SetWideStringSlotValue(2, m_title708.c_str());
    m_caption728.assign(sub_14066d170(this, L"TBD_STR_00_000", 0, 0));
    const int count = data->count480;
    SetText(m_count748, count, sub_14066d170(this, L"TBD_STR_00_001", 0, 0));
    const wchar_t* number_format = sub_14066d170(this, L"TBD_STR_01_001", 0, 0);
    for (int i = 0; i < data->tournament_count3dc; ++i) {
        if (i >= kRowCount) break;
        const RecordTournamentResult result(data->tournaments0a0[m_first9e8 + i]);
        if (result.is_special) {
            const wchar_t* name = sub_14066d170(this, L"TBD_STR_01_002", 0, 0);
            m_names768[i].assign(name, std::wcslen(name));
        } else {
            wchar_t buffer[0x40] = {};
            sub_1402ab5d0(buffer, 0x40, number_format, result.number + 1);
            m_names768[i].assign(buffer, std::wcslen(buffer));
        }
        if (result.state == kStateFinal) {
            const int place = result.place;
            if (place == 0) {
                m_places8a8[i].assign(sub_14066d170(this, L"TBD_STR_01_104", 0, 0));
            } else {
                SetText(m_places8a8[i], place + 1, sub_14066d170(this, L"TBD_STR_01_102", 0, 0));
            }
        } else if (result.state == kStateOpen) {
            m_places8a8[i].assign(L"-");
        } else {
            int place;
            if (result.state == kStatePlaced && (place = result.place) >= 0) {
                SetText(m_places8a8[i], place + 1, sub_14066d170(this, L"TBD_STR_01_101", 0, 0));
            } else {
                m_places8a8[i].assign(sub_14066d170(this, L"TBD_STR_01_100", 0, 0));
            }
        }
    }
}

void RecordTenkaichi::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        if (!m_library1f0->IsLoaded()) return;
        m_library1f0->Register("../../TENKAICHI_ICON/swf/TENKAICHI_ICON.swf");
        OggyBase::vf08(0, -1, -1);
        sub_14066d890(this, 4, 0, 0);
        SetTexts(&m_data1f8);
        SendTexts();
    } else {
        OggyBase::vf09(elapsed);
    }
}

void RecordTenkaichi::SendTexts() {
    SetIntegerSlotValue(0, m_data1f8.tournament_count3dc);
    SetIntegerSlotValue(1, 0);
    SetIntegerSlotValue(28, m_first9e8);
    SetWideStringSlotValue(2, m_title708.c_str());
    SetWideStringSlotValue(3, m_caption728.c_str());
    SetWideStringSlotValue(4, m_count748.c_str());
    for (int i = 0; i < kRowCount; ++i) {
        SetWideStringSlotValue(5 + i, m_names768[i].c_str());
        SetWideStringSlotValue(15 + i, m_places8a8[i].c_str());
    }
}
}}}  // namespace XG::Game::Menu
