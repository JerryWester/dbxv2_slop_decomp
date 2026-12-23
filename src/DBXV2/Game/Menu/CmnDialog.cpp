#include "XG/Heap.h"
#include "Game/Menu/CmnDialog.h"
#include <cwchar>
#include "Game/Common/Message/File.h"
#include "Game/Common/KeyboardSystem.h"
#include "Game/Common/Pad/CSystem.h"
#include "Game/Sound/Handle.h"

#undef interface  // from objbase.h

// Out of line in retail.
namespace std {
extern template basic_string<wchar_t>& basic_string<wchar_t>::assign(const wchar_t*);
}

namespace XG {
namespace Game {
namespace Common {
const wchar_t* sub_1402e5260(const wchar_t* text, int size, int second, int third, int fourth);  // replaces button marks
}
namespace Menu {
const char* sub_1402b9940();  // language suffix

// Texture state helpers: readiness, set-up, and the path of a texture.
int sub_1401db030(const FesReceptionState* state);
void sub_14068e650(FesReceptionState* state, int first, int second);
void sub_14068d560(FesReceptionState* state, std::wstring* path, int kind, int character, const void* name,
                   int costume, const void* unused30);

extern const char* const g_1414bad70[2];  // the files of the movie CMNWIN
extern const int g_1410e0b3c;             // cue of the opening, 5

CmnDialog::CmnDialog()
    : OggyBaseSe(2, 8), m_mode1f0(0), m_text1f8(L""), m_time278(0.0f), m_messages280(1), m_image_path340(L""),
      m_image_state360(0), m_update_text368(0) {
    for (int i = 0; i < 2; ++i) {
        SetSourceCharacterFile(i, g_1414bad70[i], 1, 0);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();

    std::string path("data/msg/dialog_", 16);
    path += sub_1402b9940();
    path += ".msg";
    Battle::SetCharacterFile(&m_messages280, 0, path.c_str(), 1, 0x80);
    Battle::RequestCharacterFiles(&m_messages280);
}

CmnDialog::~CmnDialog() {
    Common::Keyboard::CSystem::GetInstancePtr()->SetUnk10(1);
    Common::Pad::CSystem::GetInstancePtr()->SetMode(1, 0);
    Battle::ReleaseCharacterFiles(&m_messages280);
}

void CmnDialog::Open(int mode, const wchar_t* text, int value4, const wchar_t* first_button,
                     const wchar_t* second_button, int value5, int value370, int value374) {
    m_unk370 = value370;
    m_unk374 = value374;
    if (text == nullptr) return;
    if (first_button != nullptr) {
        m_first_button218 = first_button;
    } else {
        m_first_button218.clear();
    }
    if (second_button != nullptr) {
        m_second_button238 = second_button;
    } else {
        m_second_button238.clear();
    }
    m_mode1f0 = mode;
    m_text1f8 = text;
    if (m_text1f8.empty()) m_text1f8 = L" ";
    SetIntegerSlotValue(0, mode);
    m_shown_text378 = Common::sub_1402e5260(m_text1f8.c_str(), 32, 2, m_unk370, m_unk374);
    SetWideStringSlotValue(1, m_shown_text378.c_str());
    SetIntegerSlotValue(4, value4);
    SetIntegerSlotValue(5, value5);
    SetIntegerSlotValue(6, 0);
    SetWideStringSlotValue(7, L" ");
}

void CmnDialog::vf09(float elapsed) {
    if (m_ui40 == nullptr) {
        if (!OggyBase::vf07()) return;
        if (!Battle::AreCharacterFilesReady(&m_messages280)) return;
        if (m_text1f8.empty()) return;
        const wchar_t* first = L"";
        const wchar_t* second = L"";
        switch (m_mode1f0) {
            case 1:
            case 6:
            case 7:
                first = GetText(L"GNL_BTN_00_002");
                break;
            case 2:
            case 4:
                first = GetText(L"GNL_BTN_00_000");
                second = GetText(L"GNL_BTN_00_001");
                break;
            case 5:
                second = GetText(L"GNL_BTN_00_002");
                break;
        }
        if (!m_first_button218.empty()) first = m_first_button218.c_str();
        if (!m_second_button238.empty()) second = m_second_button238.c_str();
        SetWideStringSlotValue(2, first);
        SetWideStringSlotValue(3, second);
        OggyBase::vf08(1, 0xffffffff, m_mode1f0 == 4 || m_mode1f0 == 5 ? 0x18 : 0xffffffff);
        m_update_text368 = m_ui40->interface->lookup(m_ui40, "UpdateText");
        m_time278 = 0.0f;
        static_cast<Sound::Handle*>(m_se_fields.service_handle)->PlayCue(g_1410e0b3c, 0, 0, 0, 0);
        return;
    }
    if (m_mode1f0 == 4 || m_mode1f0 == 5) {
        const wchar_t* name = m_image_name258.c_str();
        if (name != nullptr) {
            switch (m_image_state360) {
                case 0:
                    m_images2a0.RequestTextures(0x18, 0, 0);
                    m_image_state360 = 1;
                    break;
                case 1:
                    if (sub_1401db030(&m_images2a0)) {
                        sub_14068e650(&m_images2a0, 0x18, 0);
                        sub_14068d560(&m_images2a0, &m_image_path340, 0x12, 0, name, 0, nullptr);
                        SetWideStringSlotValue(7, m_image_path340.c_str());
                        m_image_state360 = 2;
                    }
                    break;
            }
        }
    }
    if (!IsSuspended()) {
        const wchar_t* text = Common::sub_1402e5260(m_text1f8.c_str(), 32, 2, m_unk370, m_unk374);
        Common::OggyUiNumberPrefix argument;
        argument.type = 6;
        argument.wide_string = text;
        argument.length = static_cast<int>(std::wcslen(text));
        m_ui40->interface->set_member(m_ui40, m_update_text368, nullptr, 1, &argument);
    }
    OggyBase::vf09(elapsed);
    m_time278 += elapsed;
}

void CmnDialog::Close() {
    SetIntegerSlotValue(6, 1);
}

void CmnDialog::CallQuitMenu() {
    if (m_ui40 != nullptr) {
        m_ui40->interface->invoke(m_ui40, "CallQuitMenu", nullptr, 0, nullptr);
    }
}

float CmnDialog::GetTime() const {
    return m_time278;
}

void CmnDialog::SetImageName(const wchar_t* name) {
    if (name != nullptr) m_image_name258 = name;
    if (m_image_state360 > 1) m_image_state360 = 1;
}

std::wstring CmnDialog::GetImageName() const {
    return m_image_name258;
}

void CmnDialog::UseNoPad() {
    Common::Pad::CSystem::GetInstancePtr()->SetMode(0, 0);
}

void CmnDialog::SetPad(int pad) {
    if (static_cast<unsigned int>(pad) > 8) return;
    if (pad == 8) {
        Common::Pad::CSystem::GetInstancePtr()->SetMode(0, 0);
    } else {
        Common::Keyboard::CSystem::GetInstancePtr()->SetUnk10(0);
        Common::Pad::CSystem::GetInstancePtr()->SetPad(pad);
    }
}

const wchar_t* CmnDialog::GetText(const wchar_t* key) {
    if (Battle::AreCharacterFilesReady(&m_messages280)) {
        const void* data = Battle::GetLoadedCharacterFile(&m_messages280, 0);
        if (data != nullptr) {
            return Common::Message::MsgData::ResolveTextW(static_cast<const Common::Message::MsgData*>(data), key, 0);
        }
    }
    return nullptr;
}
}  // namespace Menu
}  // namespace Game
}  // namespace XG
