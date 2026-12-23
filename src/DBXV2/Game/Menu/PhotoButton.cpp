#include "XG/Heap.h"
#include "Game/Menu/PhotoButton.h"

namespace XG { namespace Game { namespace Menu {
extern const char* g_photo_button_files_1414c1150[2];  // movie and textures
extern const wchar_t* g_photo_button_texts_1414c1170[];  // message keys; may be null

const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
std::wstring sub_1402e4830(int button);  // markup of a button

// The part of Common::InputMgr that the guide reads; its field is private there.
struct PhotoInputView {
    int GetControlType();  // 0x1402f2460, 2 = keyboard; name as in Battle/Command.cpp
    unsigned char unknown00[0x8cc];
    int is_changed;
};
extern PhotoInputView* g_141568158;

enum { kNoText = 24 };

PhotoButton::PhotoButton() : OggyBase(2, 2), m_is_changed1e0(0), m_buttons1e4(0) {
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_photo_button_files_1414c1150[i], 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/photo_text", 1);
    OggyBase::vf05();
}

PhotoButton::~PhotoButton() {
    Battle::ReleaseCharacterFiles(&m_char_files);
    sub_14066dbd0(this);
}

void PhotoButton::sub_1407a33a0(int buttons) {
    if (m_buttons1e4 != buttons) {
        m_is_changed1e0 = 1;
        m_buttons1e4 = buttons;
    }
}

void PhotoButton::vf09(float elapsed) {
    if (!m_ui40) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, -1, -1);
            sub_14066d890(this, 3, 0, 0);
        }
        return;
    }
    if (g_141568158->is_changed || m_is_changed1e0) {
        m_is_changed1e0 = 0;
        UpdateGuide();
    }
    OggyBase::vf09(elapsed);
}

int PhotoButton::AddButton(int button, int text) {
    const wchar_t* label = L"";
    if (text != kNoText) {
        const wchar_t* key = g_photo_button_texts_1414c1170[text];
        if (key) label = sub_14066d170(this, key, 1, 0);
    }
    m_guide1e8 += L" ";
    m_guide1e8 += sub_1402e4830(button);
    m_guide1e8 += label;
    return 1;
}

void PhotoButton::UpdateGuide() {
    int is_visible = 1;
    std::wstring& guide = m_guide1e8;
    std::wstring().swap(guide);
    guide = L"";
    const int is_keyboard = g_141568158->GetControlType() == 2;
    switch (m_buttons1e4) {
    case 1:
        AddButton(is_keyboard ? 0xf5 : 0x1f, 7);
        AddButton(is_keyboard ? 0x148 : 0xc, 10);
        AddButton(0xb, 4);
        AddButton(5, 21);
        break;
    case 2:
        AddButton(is_keyboard ? 0xf5 : 0x1f, 7);
        AddButton(is_keyboard ? 0x148 : 0xc, 10);
        AddButton(5, 21);
        break;
    case 3:
        AddButton(is_keyboard ? 0xf5 : 0x1f, 7);
        AddButton(is_keyboard ? 0x148 : 0xc, 10);
        AddButton(0xb, 4);
        AddButton(5, 8);
        AddButton(0x21, 19);
        break;
    case 4:
        AddButton(is_keyboard ? 0xf5 : 0x1f, 7);
        AddButton(is_keyboard ? 0x148 : 0xc, 10);
        AddButton(0xb, 4);
        AddButton(5, 8);
        break;
    case 5:
        AddButton(is_keyboard ? 0xf5 : 0x1f, 7);
        AddButton(0xb, 4);
        AddButton(5, 15);
        AddButton(6, 17);
        AddButton(0x21, 19);
        break;
    case 6:
        AddButton(is_keyboard ? 0xf5 : 0x1f, 7);
        AddButton(0xb, 4);
        AddButton(5, 15);
        break;
    case 7:
        AddButton(is_keyboard ? 0xfb : 9, kNoText);
        AddButton(is_keyboard ? 0xfd : 0xa, 11);
        AddButton(is_keyboard ? 0xfa : 7, kNoText);
        AddButton(is_keyboard ? 0xfc : 8, 12);
        AddButton(5, 20);
        AddButton(0x21, 0);
        AddButton(is_keyboard ? 0xe8 : 0x22, 3);
        break;
    case 8:
        AddButton(is_keyboard ? 0xfb : 9, kNoText);
        AddButton(is_keyboard ? 0xfd : 0xa, 11);
        AddButton(is_keyboard ? 0xfa : 7, kNoText);
        AddButton(is_keyboard ? 0xfc : 8, 12);
        AddButton(5, 20);
        AddButton(6, 17);
        AddButton(0x21, 0);
        AddButton(is_keyboard ? 0xe8 : 0x22, 3);
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        AddButton(0x21, 0);
        AddButton(is_keyboard ? 0xe8 : 0x22, 3);
        break;
    case 14:
        AddButton(is_keyboard ? 0xe8 : 0x22, 3);
        break;
    case 0:
        is_visible = 0;
        break;
    default:
        is_visible = 0;
        break;
    }
    SetIntegerSlotValue(0, is_visible);
    SetWideStringSlotValue(1, guide.c_str());
}
}}}  // namespace XG::Game::Menu
