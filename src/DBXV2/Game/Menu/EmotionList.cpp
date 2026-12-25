#include "XG/Heap.h"
#include "Game/Menu/EmotionList.h"
#include "Game/Sound/Handle.h"

// The texts call the out-of-line assignment of a C string (0x14019d500).
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::operator=(const wchar_t*);
extern template void vector<int>::_Tidy();  // 0x1400577f0, called by the destructor
}

namespace XG { namespace Game { namespace Menu {
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
extern const char* g_emotion_list_files_1414bb568[2];  // CHATLIST.iggy, .iggytex
extern const int g_menu_event_cues_1410e0b28[];
// The way of sorting that was chosen last, kept while no list exists.
extern int g_emotion_list_sort_14158beb4;

EmotionList::EmotionList(int mode)
    : OggyBaseSe(2, 27), m_guide228(nullptr), m_mode230(mode), m_top258(0), m_sort25c(0), m_selected260(-1) {
    const int sort = g_emotion_list_sort_14158beb4;
    m_sort25c = sort;
    if (mode == 1 || (mode == 2 && sort >= 2)) m_sort25c = 0;
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_emotion_list_files_1414bb568[i], 1, 0);
    }
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/emotion_text", 1);
    OggyBaseSe::vf05();
    m_sort_text238.clear();
    m_empty208 = L" ";
    m_guide228 = new (nullptr, -1, nullptr) ButtonGuide();
    sub_14050d210();
}

inline EmotionList::~EmotionList() {
    sub_14066dbd0(this);
    ReleaseUiMovie();
    g_emotion_list_sort_14158beb4 = m_sort25c;
    if (m_guide228) {
        delete m_guide228;
        m_guide228 = nullptr;
    }
}

void EmotionList::vf13(const OggyEventPrefix* event) {
    SetMenuFlagMask(1, 1);
    m_guide228->SetGuide(0, 0, 0);
}

void EmotionList::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended()) return;
    OggyBaseSe::vf11(context);
    if (m_guide228) m_guide228->vf11(context);
}

int EmotionList::GetSelectedMotion() {
    if (m_selected260 < 0) return -1;
    int id = m_entries1f0[m_selected260].id;
    if (id < 0) return -1;
    return id * 2 + 100;
}

void EmotionList::vf09(float elapsed) {
    if (!m_ui40) {
        if (!OggyBaseSe::vf07()) return;
        if (!m_guide228->vf07()) return;
        sub_14050cf80();
        OggyBaseSe::vf08(1, -1, -1);
        sub_14066d890(this, 0, 0, 0);
        SetWideStringSlotValue(24, sub_14066d170(this, L"EMO_STR_00_000", 0, 0));
        SetIntegerSlotValue(25, 1);
        SetIntegerSlotValue(0, static_cast<int>(m_entries1f0.size()));
        const int sort_nums[kModeNum] = {1, 1, 2, 3};
        SetIntegerSlotValue(21, sort_nums[m_mode230]);
        SetIntegerSlotValue(23, m_sort25c);
        m_guide228->SetGuide(5, 0, 0);
        static_cast<Sound::Handle*>(m_se_fields.service_handle)
            ->PlayCue(g_menu_event_cues_1410e0b28[7], 0, 0, 0, 0);
    } else {
        OggyBaseSe::vf09(elapsed);
        m_guide228->vf09(elapsed);
    }
}

int EmotionList::GetSelectedId() {
    if (m_selected260 < 0) return -1;
    return m_entries1f0[m_selected260].id;
}

inline void EmotionList::SetSort(int sort) {
    const wchar_t* keys[kModeNum][kSortNum] = {
        {nullptr, nullptr, nullptr},
        {L"EMO_STR_00_001", nullptr, nullptr},
        {L"EMO_STR_00_001", L"EMO_STR_00_002", nullptr},
        {L"EMO_STR_00_001", L"EMO_STR_00_003", L"EMO_STR_00_004"},
    };
    m_sort25c = sort;
    const wchar_t* key = keys[m_mode230][sort];
    m_sort_text238 = key ? sub_14066d170(this, key, 0, 0) : L"";
    SetWideStringSlotValue(22, m_sort_text238.c_str());
}

void EmotionList::SetPosition(int kind, int value) {
    switch (kind) {
    case 0:
        for (int i = 0; i < kRowNum; ++i) {
            unsigned int index = value + i;
            const std::wstring& name = m_entries1f0.size() <= index ? m_empty208 : m_entries1f0[index].name;
            SetWideStringSlotValue(1 + i, name.c_str());
        }
        for (int i = 0; i < kRowNum; ++i) {
            SetIntegerSlotValue(11 + i, value + i + 1);
        }
        m_top258 = value;
        break;
    case 1:
        m_selected260 = m_top258 + value;
        SetIntegerSlotValue(26, 1);
        break;
    case 2:
        SetSort(value);
        break;
    }
}

}}}  // namespace XG::Game::Menu
