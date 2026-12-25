#include "XG/Heap.h"
#include "Game/Menu/CSSkillSelect.h"
#include "Game/Common/Message/File.h"
#include "Game/Menu/Character.h"
#include "Game/Menu/TitleCmn.h"
#include <cwchar>

namespace std {
extern template basic_string<wchar_t>::basic_string(const wchar_t*);  // 0x1401ca950
}

namespace XG { namespace Game { namespace Menu {
using Common::Message::MsgData;

const wchar_t* sub_14061a320(const wchar_t* key, const void* messages);  // text of a message

// The figure of the menu.
struct CSSkillSelectFigure {
    unsigned char unknown00[0x114];
    int motion114;
};
struct CSSkillSelectService {
    Character* sub_140668c10(int figure);
    TitleCmn* sub_140668cc0();
};
extern CSSkillSelectService* g_1415681d0;
struct CSSkillSelectCamera {
    int sub_1406590d0();  // GUESS: the figure that is shown; body not read
};
extern CSSkillSelectCamera* g_141587e10;

extern const char* g_skill_select_files_1414bb460[2];  // POPUP_SKILLSEL.iggy, .iggytex
extern const wchar_t* g_skill_select_title_1414bb470;     // ACL_DLG_02_000
extern const wchar_t* g_skill_select_button0_1414bb478;   // ACL_BTN_02_003
extern const wchar_t* g_skill_select_button1_1414bb480;   // ACL_BTN_02_002
extern const wchar_t* g_skill_select_button2_1414bb488;   // ACL_BTN_02_001
extern const wchar_t** g_skill_select_help_1414bb490[2];  // three keys for each mode

CSSkillSelect::CSSkillSelect(int mode, int selected)
    : OggyBaseSe(2, 7), m_open_at_once1f0(1), m_mode1f4(mode), m_state1f8(kStateLoad), m_first_selected1fc(selected),
      m_selected200(selected), m_help208(nullptr), m_guide210(nullptr) {
    for (unsigned int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_skill_select_files_1414bb460[i], 1, 0);
    }
    SetFileIndices(0, 1);
    if (m_mode1f4 == kModeEdit) {
        SetMessageSourceFile("data/msg/tribeselect_text", 1);
    } else if (m_mode1f4 == kModeLobby) {
        SetMessageSourceFile("data/msg/lobby_menu_text", 1);
    }
    OggyBaseSe::vf05();
    m_help208 = new (nullptr, -1, nullptr) CmnGuideWindow(0, L"");
    if (m_mode1f4 == kModeEdit) {
        m_guide210 = new (nullptr, -1, nullptr) ButtonGuide();
        g_1415681d0->sub_140668cc0()->SetValueAndTitle(4, 86);
        CSSkillSelectService* service = g_1415681d0;
        Character* figure = service->sub_140668c10(g_141587e10->sub_1406590d0());
        if (figure && reinterpret_cast<CSSkillSelectFigure*>(figure)->motion114 != 0) figure->SetMotion(6, 0);
    }
}

inline CSSkillSelect::~CSSkillSelect() {
    if (m_help208) {
        delete m_help208;
        m_help208 = nullptr;
    }
    if (m_guide210) {
        delete m_guide210;
        m_guide210 = nullptr;
    }
}

namespace {
inline bool IsSameKey(const wchar_t* a, const wchar_t* b) { return wcscmp(a, b) == 0; }
}  // namespace

void CSSkillSelect::vf13(const OggyEventPrefix*) {
    m_state1f8 = kStateClose;
}

void CSSkillSelect::SetHelpText(const wchar_t* text) {
    if (!m_help208) return;
    if (text) {
        m_help208->SetText(text);
        return;
    }
    const MsgData* messages = static_cast<const MsgData*>(Battle::GetLoadedCharacterFile(&m_char_files, 0));
    int count = MsgData::GetCount(messages);
    for (int i = 0; i < count; ++i) {
        const wchar_t* name = static_cast<const wchar_t*>(MsgData::GetName(messages, i));
        const wchar_t* help = static_cast<const wchar_t*>(MsgData::GetText(messages, i, 0));
        if (IsSameKey(name, g_skill_select_help_1414bb490[m_mode1f4][m_selected200])) {
            m_help208->SetText(help);
            break;
        }
    }
}

void CSSkillSelect::vf11(Eva::EmDrawContext* context) {
    OggyBaseSe::vf11(context);
    if (m_help208) m_help208->vf11(context);
    if (m_guide210) m_guide210->vf11(context);
}

void CSSkillSelect::Open() {
    if (m_state1f8 == kStateReady) m_state1f8 = kStateOpen;
}

void CSSkillSelect::vf04() {
    if (m_help208) {
        delete m_help208;
        m_help208 = nullptr;
    }
    if (m_guide210) {
        delete m_guide210;
        m_guide210 = nullptr;
    }
}

void CSSkillSelect::GetSelected(int* selected) { *selected = m_selected200; }

int CSSkillSelect::IsReady() { return m_state1f8 == kStateReady; }

void CSSkillSelect::Reset() {
    if (m_state1f8 != kStateClosed) return;
    SetMenuFlagMask(1, 0);
    m_selected200 = m_first_selected1fc;
    m_state1f8 = kStateReady;
}

void CSSkillSelect::SetOpenAtOnce(int is_enabled) { m_open_at_once1f0 = is_enabled; }

void CSSkillSelect::vf09(float elapsed) {
    if (IsSuspended()) return;
    OggyBaseSe::vf09(elapsed);
    if (m_help208) m_help208->vf09(elapsed);
    if (m_guide210) m_guide210->vf09(elapsed);
    switch (m_state1f8) {
    case kStateLoad:
        if (m_help208 && !m_help208->vf07()) return;
        if (m_guide210 && !m_guide210->vf07()) return;
        if (!OggyBaseSe::vf07()) return;
        OggyBaseSe::vf08(1, -1, -1);
        m_state1f8 = kStateReady;
        // fall through
    case kStateReady:
        if (!m_open_at_once1f0) return;
        m_state1f8 = kStateOpen;
        // fall through
    case kStateOpen:
        SetIntegerSlotValue(0, 0);
        SetIntegerSlotValue(1, m_first_selected1fc);
        SetWideStringSlotValue(
            3, sub_14061a320(g_skill_select_title_1414bb470, Battle::GetLoadedCharacterFile(&m_char_files, 0)));
        SetWideStringSlotValue(
            4, sub_14061a320(g_skill_select_button0_1414bb478, Battle::GetLoadedCharacterFile(&m_char_files, 0)));
        SetWideStringSlotValue(
            5, sub_14061a320(g_skill_select_button1_1414bb480, Battle::GetLoadedCharacterFile(&m_char_files, 0)));
        SetWideStringSlotValue(
            6, sub_14061a320(g_skill_select_button2_1414bb488, Battle::GetLoadedCharacterFile(&m_char_files, 0)));
        if (m_guide210) m_guide210->SetGuide(13, 0, 0);
        if (m_help208) m_help208->Start();
        SetHelpText(nullptr);
        m_state1f8 = kStateShown;
        break;
    case kStateClose:
        if (m_mode1f4 == kModeLobby) {
            SetMenuFlagMask(1, 1);
            if (m_help208) m_help208->End();
        } else {
            OggyBaseSe::vf12();
        }
        m_state1f8 = kStateClosed;
        break;
    }
}

}}}  // namespace XG::Game::Menu
