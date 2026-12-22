#include "XG/Heap.h"
#include "Game/Menu/TTLRecordStats.h"
#include "Game/Common/OggyLibraryBase.h"
#include "Game/Menu/FesReceptionState.h"
#include <cstring>

// Some SDK header defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
extern const char* g_ttl_record_files_1414c4468[2];     // movie and textures of the page
extern const char* g_ttl_record_members_1414c4410[11];  // names of m_members1f8

// GUESS: view of the global menu service. Its shared movie library makes the
// page's own copy unnecessary.
struct TTLRecordMenuService {
    unsigned char unknown000[0x630];
    void* library630;
};
extern TTLRecordMenuService* g_1415681d0;

// GUESS: names. Texts of a figure.
struct TTLFigureTexts {
    TTLFigureTexts(int first, int second, float scale, int fourth);  // 0x140616620
    std::wstring texts[55];
};

int sub_1401db030(const FesReceptionState* state);
void sub_14068e650(FesReceptionState* state, int first, int second);
// Fill in the values of the local player.
void sub_140655ae0(TTLRecordData* data);
void sub_140655a70(TTLRecordRank* rank);

TTLRecordStats::TTLRecordStats(const TTLRecordData* data, const TTLRecordRank* rank)
    : OggyBaseSe(2, 3), m_library1f0(nullptr), m_textures250(nullptr), m_figure_texts258(nullptr),
      m_data260(nullptr), m_rank268(nullptr), m_page270(kPageNone), m_input_enabled274(0), m_is_local_player278(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_ttl_record_files_1414c4468[i], 1, 0);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/record_text", 1);
    OggyBase::vf05();
    if (!g_1415681d0->library630) {
        m_library1f0 = new (nullptr, -1, nullptr) Common::OggyLibraryBase();
        m_library1f0->SetFiles("data/ui/iggy/ttl/COMMON_TTL.iggy", "data/ui/iggy/ttl/COMMON_TTL.iggytex", 1, 1);
        m_library1f0->RequestFiles();
    }
    std::memset(m_members1f8, 0, sizeof(m_members1f8));
    m_textures250 = new (nullptr, -1, nullptr) FesReceptionState();
    m_textures250->RequestTextures(9, 0, 0);
    m_figure_texts258 = new (nullptr, -1, nullptr) TTLFigureTexts(0x20, 4, 1.0f, 0);
    if (data && rank) {
        m_data260 = new (nullptr, -1, nullptr) TTLRecordData(data);
        m_rank268 = new (nullptr, -1, nullptr) TTLRecordRank(rank);
        m_is_local_player278 = 0;
    } else {
        TTLRecordData local_data;
        sub_140655ae0(&local_data);
        m_data260 = new (nullptr, -1, nullptr) TTLRecordData(&local_data);
        TTLRecordRank local_rank;
        sub_140655a70(&local_rank);
        m_rank268 = new (nullptr, -1, nullptr) TTLRecordRank(&local_rank);
        m_is_local_player278 = 1;
    }
    SetMenuFlagMask(1, 1);
}

TTLRecordStats::~TTLRecordStats() {
    if (m_library1f0) {
        delete m_library1f0;
        m_library1f0 = nullptr;
    }
    if (m_data260) {
        delete m_data260;
        m_data260 = nullptr;
    }
    if (m_rank268) {
        delete m_rank268;
        m_rank268 = nullptr;
    }
    if (m_textures250) {
        delete m_textures250;
        m_textures250 = nullptr;
    }
    if (m_figure_texts258) {
        delete m_figure_texts258;
        m_figure_texts258 = nullptr;
    }
    std::memset(m_members1f8, 0, sizeof(m_members1f8));
}

void TTLRecordStats::vf17(const OggyEventPrefix* event) {
    if (event->value_count < 1) return;
    if (static_cast<int>(event->first_number) == 0) m_input_enabled274 = 1;
}

int TTLRecordStats::sub_1408ca4c0() { return m_input_enabled274; }

void TTLRecordStats::sub_1408ca4d0() { SetIntegerSlotValue(2, 1); }

void TTLRecordStats::sub_1408ca4e0(int page) {
    m_page270 = page;
    if (IsSuspended()) {
        sub_14066dbd0(this);
        ReleaseUiMovie();
    } else {
        ShowPage();
    }
    m_input_enabled274 = 0;
    SetMenuFlagMask(1, 0);
}

void TTLRecordStats::vf09(float elapsed) {
    if (IsSuspended()) return;
    if (!m_ui40) {
        if (!OggyBase::vf07()) return;
        if (m_library1f0 && !m_library1f0->IsLoaded()) return;
        if (m_textures250 && !sub_1401db030(m_textures250)) return;
        if (m_library1f0) m_library1f0->Register("../../../TTL_MENU/COMMON_TTL/swf/COMMON_TTL.swf");
        OggyBase::vf08(0, -1, 9);
        sub_14066d890(this, 4, 0, 0);
        for (unsigned int i = 0; i < kMemberCount; ++i) {
            m_members1f8[i] = m_ui40->interface->lookup(m_ui40, g_ttl_record_members_1414c4410[i]);
        }
        sub_14068e650(m_textures250, 9, 0);
        ShowPage();
    } else {
        OggyBase::vf09(elapsed);
    }
}

void TTLRecordStats::GetTitleKey(std::wstring& key) {
    const std::wstring title = L"TRD_STR_10_000";
    key = title;
}

void TTLRecordStats::ShowPage() {
    if (m_page270 == kPageNone) return;
    SetIntegerSlotValue(0, m_page270);
    const TTLRecordData* data = m_data260;
    if (!data || !m_rank268) return;
    switch (m_page270) {
    case kPageStats:
        sub_1408cb0b0(data, m_rank268);
        break;
    case kPageDeck: {
        const unsigned char is_visible = m_rank268->is_deck_visible1;
        SetIntegerSlotValue(1, is_visible != 0);
        if (is_visible) {
            sub_1408ca670(data);
            sub_1408ca920(data);
        }
        break;
    }
    }
}
}}}  // namespace XG::Game::Menu
