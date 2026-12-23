#include "XG/Heap.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Common/InputMgr.h"

namespace std {
extern template basic_string<wchar_t>::~basic_string();  // 0x140049330
}
namespace XG { namespace Game { namespace Menu {
extern Common::InputMgr* g_141568158;
extern const char* g_button_guide_files[2];                    // dat_1414bf920: the movie and its textures
extern const wchar_t* const g_button_guide_labels_1410de990[];  // message names

const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
std::wstring sub_1402e4830(int icon);              // markup of an icon
std::wstring sub_1402e4870(int button, int size);  // markup of a button of the current device
int sub_1402e40e0(unsigned int key);               // icon of a virtual key
int sub_1402e5080(int action);                     // icon of the key set for an action
int sub_1402e5120(int button, int pad);            // icon of a pad button

enum { kControlKeyboard = 2 };
// GUESS: names, from the labels most guides end with.
enum { kButtonDecide = 33, kButtonCancel = 34 };
enum { kLabelDecide = 0, kLabelCancel = 3, kLabelNone = 131 };

ButtonGuide::ButtonGuide()
    : OggyBase(2, 2), m_is_dirty1e0(0), m_is_shown1e4(1), m_guide1e8(0), m_extra_guide1ec(0) {
    for (int i = 0; i < 2; ++i) SetSourceCharacterFile(i, g_button_guide_files[i], 1, 0);
    SetFileIndices(0, 1);
    SetMessageSourceFile("data/msg/button_navi_text", 1);
    OggyBase::vf05();
}

ButtonGuide::~ButtonGuide() { sub_14066dbd0(this); }

const wchar_t* ButtonGuide::GetLabel(int label) {
    const wchar_t* text = L"";
    if (label != kLabelNone) {
        const wchar_t* key = g_button_guide_labels_1410de990[label];
        if (key) text = sub_14066d170(this, key, 1, 0);
    }
    return text;
}

void ButtonGuide::SetGuide(int guide, int is_forced, int extra) {
    if (is_forced || m_guide1e8 != guide) {
        m_is_dirty1e0 = 1;
        m_is_shown1e4 = 1;
        m_guide1e8 = guide;
        m_extra_guide1ec = extra;
    }
}

void ButtonGuide::SetGuide(int is_shown, int guide, int is_forced, int extra) {
    if (is_forced || m_guide1e8 != guide) {
        m_extra_guide1ec = extra;
        m_is_dirty1e0 = 1;
        m_is_shown1e4 = is_shown;
        m_guide1e8 = guide;
    }
}

void ButtonGuide::vf09(float elapsed) {
    if (!m_ui40) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(1, 0xffffffff, 0xffffffff);
            sub_14066d890(this, 1, 0, 0);
        }
        return;
    }
    if (g_141568158->IsChanged() || m_is_dirty1e0) {
        m_is_dirty1e0 = 0;
        int is_shown = m_is_shown1e4;
        std::wstring& text = m_text1f0;
        std::wstring().swap(text);
        text.clear();
        AddGuide(m_extra_guide1ec);
        if (!AddGuide(m_guide1e8)) is_shown = 0;
        SetIntegerSlotValue(0, is_shown);
        SetWideStringSlotValue(1, m_text1f0.c_str());
    }
    OggyBase::vf09(elapsed);
}

int ButtonGuide::AddButton(int button, int label, int size) {
    const wchar_t* text = GetLabel(label);
    std::wstring& out = m_text1f0;
    out += L" ";
    Common::InputMgr* input = g_141568158;
    const int pad = input->GetCurrentPad();
    if (input->GetControlType() == kControlKeyboard) {
        // Some actions have fixed keys or keys the player can change.
        if (label == 36 && button == 17) {
            out += sub_1402e4830(30);
        } else if ((label == 18 || label == 128) && button == 29) {
            out += sub_1402e4830(26);
            out += sub_1402e4830(27);
        } else if (label == 92 && button == 28) {
            out += sub_1402e4830(24);
            out += sub_1402e4830(25);
        } else if (button == 25 && (label == 98 || label == 27)) {
            Common::InputMgr::KeyConfig scan;
            Common::InputMgr::KeyConfig keys;
            input->ReadScanKeys(0, scan);
            input->ConvertScanToVirtual(scan.keys, keys.keys);
            out += sub_1402e4870(sub_1402e40e0(keys.keys[21]), size);
        } else if (label == 19 && button == 31) {
            Common::InputMgr::KeyConfig keys;
            input->GetDefaultKeys(keys);
            out += sub_1402e4830(sub_1402e40e0(keys.keys[20]));
        } else if (label == 108) {
            out += sub_1402e4830(sub_1402e5080(16));
        } else {
            out += sub_1402e4870(button, size);
        }
    } else if (label == 108) {
        out += sub_1402e4830(sub_1402e5120(10, pad));
    } else {
        out += sub_1402e4870(button, size);
    }
    out += text;
    return 1;
}

int ButtonGuide::AddGuide(int guide) {
    switch (guide) {
    case 0:
        return 0;
    case 1:
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 2:
    case 30:
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 3:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(5, 17, 2);
        AddButton(6, 43, 2);
        break;
    case 4:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(5, 17, 2);
        AddButton(6, 43, 2);
        AddButton(31, 19, 2);
        break;
    case 5:
    case 13:
    case 104:
    case 130:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 6:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(32, 6, 2);
        break;
    case 7:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, 4, 2);
        AddButton(5, 17, 2);
        AddButton(6, 43, 2);
        break;
    case 8:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, 4, 2);
        AddButton(5, 17, 2);
        AddButton(6, 43, 2);
        AddButton(32, 61, 2);
        break;
    case 9:
        AddButton(32, 11, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, 4, 2);
        AddButton(5, 17, 2);
        AddButton(6, 43, 2);
        break;
    case 10:
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(32, 6, 2);
        break;
    case 11:
        AddButton(kButtonDecide, 2, 2);
        break;
    case 12:
        AddButton(kButtonDecide, 2, 2);
        AddButton(kButtonCancel, 15, 2);
        break;
    case 14:
        AddButton(5, 27, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 15:
        AddButton(5, 28, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 16:
        AddButton(6, 46, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 17:
        AddButton(5, 27, 2);
        AddButton(6, 46, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 18:
        AddButton(5, 28, 2);
        AddButton(6, 46, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 19:
        AddButton(6, 57, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 20:
        AddButton(6, 57, 2);
        AddButton(5, 27, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 21:
        AddButton(6, 57, 2);
        AddButton(5, 28, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 22:
        AddButton(8, 58, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 23:
        AddButton(8, 58, 2);
        AddButton(5, 27, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 24:
        AddButton(8, 58, 2);
        AddButton(5, 28, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 25:
        AddButton(8, 58, 2);
        AddButton(6, 57, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 26:
        AddButton(8, 58, 2);
        AddButton(6, 57, 2);
        AddButton(5, 27, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 27:
        AddButton(8, 58, 2);
        AddButton(6, 57, 2);
        AddButton(5, 28, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 28:
        AddButton(6, 57, 2);
        break;
    case 29:
        AddButton(6, 57, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 31:
        AddButton(kButtonDecide, 14, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 32:
    case 89:
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 33:
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 34:
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 35:
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(6, 62, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 36:
        AddButton(6, 19, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 37:
        AddButton(6, 19, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 38:
        AddButton(6, 19, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 39:
        AddButton(6, 16, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 40:
        AddButton(6, 44, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 41:
        AddButton(5, 45, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 42:
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(5, 45, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 43:
        AddButton(5, 45, 2);
        AddButton(6, 19, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 44:
        AddButton(5, 45, 2);
        AddButton(6, 16, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 45:
        AddButton(6, 16, 2);
        AddButton(19, 36, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 47:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(6, 43, 2);
        break;
    case 48:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(6, 43, 2);
        AddButton(31, 19, 2);
        break;
    case 49:
        AddButton(5, 103, 2);
        AddButton(10, 104, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 50:
        AddButton(5, 103, 2);
        AddButton(10, 104, 2);
        AddButton(6, 19, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 51:
        AddButton(5, 103, 2);
        AddButton(10, 104, 2);
        AddButton(6, 19, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 52:
        AddButton(5, 105, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 53:
        AddButton(5, 74, 2);
        AddButton(6, 73, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 54:
        AddButton(5, 48, 2);
        AddButton(6, 73, 2);
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 46:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 43, 2);
        AddButton(32, 61, 2);
        break;
    case 55:
        AddButton(6, 21, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 56:
        AddButton(32, 25, 2);
        AddButton(6, 21, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 57:
        AddButton(32, 26, 2);
        AddButton(6, 21, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 58:
        AddButton(5, 24, 2);
        AddButton(6, 21, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 59:
        AddButton(32, 42, 2);
        AddButton(6, 21, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 60:
        AddButton(32, 29, 2);
        AddButton(6, 21, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 61:
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 23, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 62:
        AddButton(32, 25, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 23, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 63:
        AddButton(32, 26, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 23, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 64:
        AddButton(5, 24, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 23, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 65:
        AddButton(32, 42, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 23, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 66:
        AddButton(32, 29, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 23, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 67:
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 22, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 68:
        AddButton(32, 25, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 22, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 69:
        AddButton(32, 26, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 22, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 70:
        AddButton(5, 24, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 22, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 71:
        AddButton(32, 42, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 22, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 72:
        AddButton(32, 29, 2);
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, 22, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 77:
        AddButton(6, 20, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 73:
        AddButton(32, 42, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 74:
        AddButton(32, 29, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 75:
        AddButton(6, 49, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 76:
        AddButton(6, 101, 2);
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 78:
        AddButton(kButtonDecide, 12, 2);
        break;
    case 79:
        AddButton(kButtonDecide, 7, 2);
        break;
    case 80:
        AddButton(5, 13, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 81:
        AddButton(6, 21, 2);
        AddButton(32, 52, 2);
        AddButton(5, 50, 2);
        AddButton(kButtonDecide, 51, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 82:
        AddButton(32, 52, 2);
        AddButton(5, 50, 2);
        AddButton(kButtonDecide, 51, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 83:
        AddButton(6, 21, 2);
        AddButton(32, 34, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 84:
        AddButton(32, 34, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 85:
        AddButton(6, 21, 2);
        AddButton(32, 33, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 86:
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(6, 21, 2);
        AddButton(32, 34, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 87:
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(32, 34, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 88:
        AddButton(7, kLabelNone, 2);
        AddButton(8, 18, 2);
        AddButton(6, 21, 2);
        AddButton(32, 33, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 90:
    case 156:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 35, 2);
        break;
    case 91:
        AddButton(kButtonDecide, 5, 2);
        break;
    case 92:
        AddButton(kButtonDecide, 5, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 93:
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 35, 2);
        break;
    case 94:
        AddButton(27, 18, 2);
        AddButton(kButtonDecide, 2, 2);
        break;
    case 95:
        AddButton(29, 18, 2);
        AddButton(kButtonDecide, 2, 2);
        break;
    case 96:
        AddButton(26, 18, 2);
        AddButton(kButtonDecide, 5, 2);
        break;
    case 97:
        AddButton(27, 18, 2);
        AddButton(kButtonDecide, 2, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 98:
        AddButton(29, 18, 2);
        AddButton(kButtonDecide, 2, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 99:
        AddButton(26, 18, 2);
        AddButton(kButtonDecide, 5, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 100:
    case 124:
        AddButton(27, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 101:
    case 125:
        AddButton(29, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 102:
        AddButton(26, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 103:
        AddButton(kButtonDecide, 2, 2);
        AddButton(kButtonCancel, 5, 2);
        break;
    case 105:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelNone, 2);
        AddButton(32, kLabelCancel, 2);
        break;
    case 106:
        AddButton(6, 62, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 107:
        AddButton(32, 63, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 108:
        AddButton(32, 63, 2);
        AddButton(6, 62, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 109:
    case 211:
        AddButton(32, 63, 2);
        AddButton(6, 107, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 110:
        AddButton(6, 62, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 111:
        AddButton(6, 21, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 112:
        AddButton(kButtonDecide, 47, 2);
        break;
    case 113:
        AddButton(5, 48, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 114:
    case 120:
        AddButton(27, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 115:
    case 121:
        AddButton(29, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 116:
        AddButton(26, 18, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 117:
        AddButton(26, 18, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 118:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 119:
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 122:
        AddButton(26, 18, 2);
        AddButton(28, 92, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 123:
        AddButton(28, 92, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 70, 2);
        break;
    case 126:
        AddButton(26, 18, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 127:
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 128:
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 129:
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 131:
        AddButton(5, 59, 2);
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 132:
        AddButton(5, 59, 2);
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 133:
        AddButton(5, 59, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 134:
        AddButton(5, 59, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 135:
        AddButton(5, 60, 2);
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 136:
        AddButton(5, 60, 2);
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 137:
        AddButton(5, 60, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 138:
        AddButton(6, 60, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 139:
        AddButton(5, 60, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 140:
        AddButton(6, 60, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 141:
        AddButton(6, 60, 2);
        AddButton(5, 59, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 142:
        AddButton(6, 60, 2);
        AddButton(5, 59, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 143:
        AddButton(6, 72, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 144:
        AddButton(6, 72, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 145:
        AddButton(6, 72, 2);
        AddButton(5, 71, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 146:
        AddButton(6, 72, 2);
        AddButton(5, 71, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 149:
        AddButton(6, 60, 2);
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 150:
        AddButton(6, 60, 2);
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 147:
        AddButton(6, 60, 2);
        AddButton(5, 59, 2);
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 148:
        AddButton(6, 60, 2);
        AddButton(5, 59, 2);
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 153:
        AddButton(6, 72, 2);
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 154:
        AddButton(6, 72, 2);
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 151:
        AddButton(6, 72, 2);
        AddButton(5, 71, 2);
        AddButton(32, 32, 2);
        AddButton(7, 53, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 152:
        AddButton(6, 72, 2);
        AddButton(5, 71, 2);
        AddButton(32, 32, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 155:
        AddButton(6, 54, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 35, 2);
        break;
    case 157:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 54, 2);
        break;
    case 158:
        AddButton(5, 55, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 159:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 39, 2);
        break;
    case 160:
        AddButton(6, 62, 2);
        AddButton(5, 64, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 161:
        AddButton(5, 64, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 162:
        AddButton(6, 65, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 163:
        AddButton(29, 18, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 164:
        AddButton(6, 65, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 66, 2);
        AddButton(32, 67, 2);
        AddButton(31, 68, 2);
        break;
    case 165:
        AddButton(29, 18, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 69, 2);
        break;
    case 166:
        AddButton(5, 120, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 167:
        AddButton(kButtonDecide, kLabelNone, 2);
        AddButton(kButtonCancel, 5, 2);
        break;
    case 168:
        AddButton(6, 75, 2);
        break;
    case 169:
        AddButton(6, 76, 2);
        break;
    case 170:
        AddButton(6, 77, 2);
        break;
    case 171:
        AddButton(32, 90, 2);
        AddButton(6, 79, 2);
        AddButton(5, 78, 2);
        AddButton(kButtonDecide, 80, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 172:
        AddButton(6, 79, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 173:
        AddButton(kButtonDecide, 81, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 174:
        AddButton(6, 79, 2);
        AddButton(5, 78, 2);
        AddButton(kButtonDecide, 82, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 175:
        AddButton(0x183, 83, 2);
        AddButton(6, 79, 2);
        AddButton(5, 84, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 176:
        AddButton(0x182, 83, 2);
        AddButton(6, 79, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 177:
        AddButton(kButtonDecide, 85, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 178:
        AddButton(32, 61, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, 4, 2);
        break;
    case 179:
        AddButton(6, 86, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, 7, 2);
        break;
    case 182:
        AddButton(7, kLabelNone, 2);
        AddButton(8, 87, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 180:
        AddButton(7, kLabelNone, 2);
        AddButton(8, 87, 2);
        AddButton(kButtonDecide, 89, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 181:
        AddButton(kButtonDecide, 89, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 183:
        AddButton(6, 79, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 184:
        AddButton(6, 79, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        break;
    case 185:
        AddButton(5, 88, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 186:
        AddButton(5, 88, 2);
        AddButton(6, 62, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 187:
        AddButton(32, 91, 2);
        AddButton(6, 79, 2);
        AddButton(5, 78, 2);
        AddButton(kButtonDecide, 51, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 188:
        AddButton(32, 91, 2);
        AddButton(6, 79, 2);
        AddButton(kButtonDecide, 51, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 189:
        AddButton(5, 6, 2);
        AddButton(kButtonDecide, 92, 2);
        AddButton(6, 93, 2);
        AddButton(8, 94, 2);
        break;
    case 190:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, 4, 2);
        AddButton(6, 93, 2);
        break;
    case 193:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(0x181, 4, 2);
        AddButton(6, 93, 2);
        break;
    case 194:
        AddButton(0x181, kLabelCancel, 2);
        break;
    case 191:
        AddButton(kButtonDecide, 93, 2);
        AddButton(kButtonCancel, 5, 2);
        break;
    case 192:
        AddButton(8, 94, 2);
        break;
    case 196:
        AddButton(kButtonDecide, 56, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 35, 2);
        break;
    case 197:
        AddButton(32, 95, 2);
        AddButton(5, 13, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 198:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(5, 35, 2);
        break;
    case 199:
        AddButton(5, 96, 2);
        AddButton(kButtonDecide, kLabelNone, 2);
        AddButton(kButtonCancel, 5, 2);
        break;
    case 200:
        AddButton(6, 97, 2);
        break;
    case 204:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(6, 100, 2);
        break;
    case 205:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(5, 39, 2);
        AddButton(6, 100, 2);
        break;
    case 201:
        AddButton(24, 99, 1);
        AddButton(25, 98, 1);
        break;
    case 202:
        AddButton(24, 99, 1);
        AddButton(25, 27, 1);
        break;
    case 203:
        AddButton(24, 99, 1);
        break;
    case 206:
        AddButton(4, 102, 1);
        break;
    case 207:
        AddButton(7, 106, 2);
        break;
    case 208:
        AddButton(6, 106, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 209:
        AddButton(6, 107, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 210:
        AddButton(19, 36, 2);
        AddButton(12, 38, 2);
        AddButton(6, 107, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 212:
        AddButton(6, 107, 2);
        AddButton(5, 64, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 213:
        AddButton(5, 88, 2);
        AddButton(6, 107, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 215:
        AddButton(5, 111, 2);
        AddButton(kButtonDecide, 57, 2);
        AddButton(kButtonCancel, 114, 2);
        break;
    case 216:
        AddButton(5, 112, 2);
        AddButton(kButtonDecide, 57, 2);
        AddButton(kButtonCancel, 114, 2);
        break;
    case 217:
        AddButton(5, 113, 2);
        AddButton(kButtonDecide, 57, 2);
        AddButton(kButtonCancel, 114, 2);
        break;
    case 218:
        AddButton(kButtonDecide, 57, 2);
        AddButton(kButtonCancel, 114, 2);
        break;
    case 219:
        AddButton(kButtonDecide, 117, 2);
        AddButton(kButtonCancel, 5, 2);
        break;
    case 220:
        AddButton(kButtonCancel, 5, 2);
        break;
    case 221:
        AddButton(6, 118, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 222:
        AddButton(6, 119, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 223:
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(32, 120, 2);
        break;
    case 224:
        AddButton(6, 54, 2);
        AddButton(kButtonDecide, kLabelDecide, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 225:
        AddButton(6, 121, 2);
        AddButton(kButtonDecide, 129, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 226:
        AddButton(6, 121, 2);
        AddButton(kButtonDecide, 129, 2);
        AddButton(kButtonCancel, 123, 2);
        break;
    case 227:
        AddButton(6, 121, 2);
        AddButton(5, 125, 2);
        AddButton(kButtonDecide, 65, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(32, 122, 2);
        break;
    case 228:
        AddButton(6, 121, 2);
        AddButton(5, 125, 2);
        AddButton(kButtonDecide, 127, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(32, 122, 2);
        break;
    case 229:
        AddButton(29, 128, 2);
        AddButton(6, 121, 2);
        AddButton(kButtonDecide, 129, 2);
        AddButton(kButtonCancel, kLabelCancel, 2);
        break;
    case 230:
        AddButton(5, 126, 2);
        AddButton(kButtonDecide, 51, 2);
        AddButton(kButtonCancel, 9, 2);
        break;
    case 231:
        AddButton(kButtonDecide, 51, 2);
        AddButton(kButtonCancel, 9, 2);
        break;
    case 232:
        AddButton(kButtonCancel, kLabelCancel, 2);
        AddButton(32, 120, 2);
        break;
    case 214:
        AddButton(24, 108, 2);
        break;
    default:
        return 0;
    }
    return 1;
}
}}}  // namespace XG::Game::Menu
