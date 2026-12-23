#include <cstring>
#include <cwchar>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md
#include <vector>

#include "Game/Common/InputMgr.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Common {

// Icons of buttons in texts. Texts carry marks for actions; these functions turn
// an action, a key or a button into the <img> element of the icon that belongs
// to the device in use. GUESS: all names; the numbers are places in s_icons.
namespace {

enum { ICON_UNKNOWN_KEY = 0xdf, ICON_NONE = 0xe0 };

// GUESS: from the kind and the type of a pad in InputMgr.
enum Device {
    DEVICE_NONE = -1,
    DEVICE_PAD0 = 1,        // pads 0 to 3
    DEVICE_PAD1 = 2,        // pads 4 to 7 of type 4 or 5
    DEVICE_KEYBOARD = 3,
    DEVICE_PAD1_OTHER = 4,  // pads 4 to 7 of other types; their buttons have numbers from 0x100
};

struct Icon {
    const wchar_t* source;
    unsigned int width;
    unsigned int height;
};

struct KeyIcon {
    int key;
    int icon;
};
typedef std::vector<KeyIcon> KeyIcons;

const wchar_t* s_img_begin = L"<img";                 // 0x141494a80
const wchar_t* s_img_end = L">";                      // 0x141494a88
const wchar_t* s_img_end_raised = L" voffset=\"-2\">";  // 0x141494a90
// The attributes, each with its quotation mark at the end; from 0x141494a98.
const wchar_t* s_attributes[][2] = {
    {L" src=\"", L"\""}, {L" width=\"", L"\""}, {L" height=\"", L"\""}, {L" hspace=\"", L"\""}, {L" vspace=\"", L"\""},
};
int s_device = -1;  // 0x141494ae8, what the tables below were made for
int s_kind = -1;    // 0x141494aec

}  // namespace

extern const Icon dat_141493130[];  // the icons with their sizes, not written out here

bool g_is_ready;  // 0x141582ee8, whether 0x1402e9490 has run. GUESS: all names here
// Which icon an action has; made by 0x1402e7350. The last one has all keys.
KeyIcons g_keyboard_icons_kind2;  // 0x141582ef0
KeyIcons g_keyboard_icons;        // 0x141582f08
KeyIcons g_pad_icons_kind2;       // 0x141582f20
KeyIcons g_pad_icons;             // 0x141582f38
KeyIcons g_key_icons;             // 0x141582f50

// The four large functions, not read yet.
const wchar_t* sub_1402e5280(const wchar_t* text, int size, int arg3, int arg4, int arg5, int kind);
void sub_1402e7350(int device);
void sub_1402e9490();

int sub_1401be840(wchar_t* out, std::size_t count, const wchar_t* format, ...);  // swprintf
int sub_1402b9cf0();  // whether dat_141582d04 is 8..10
extern InputMgr* g_141568158;  // the instance

inline int sub_1402ec3b0(int kind, int type) {
    if (kind == 0) return DEVICE_PAD0;
    if (kind == 2) return DEVICE_KEYBOARD;
    if (kind == 1) return type == 4 || type == 5 ? DEVICE_PAD1 : DEVICE_PAD1_OTHER;
    return DEVICE_NONE;
}

// The icon of one direction of an axis.
int sub_1402e3fc0(int axis, int value, int device) {
    if (axis >= 6) return ICON_NONE;
    const int is_positive = value > 0;
    switch (device) {
    case DEVICE_PAD0:
    case DEVICE_PAD1_OTHER: {
        // The two triggers have no entry in the second table; retail reads past it for them.
        const int sticks[6] = {0, 1, ICON_NONE, 2, 3, ICON_NONE};
        const int icons[8] = {16, 14, 17, 15, 22, 20, 23, 21};
        return icons[sticks[axis] * 2 + is_positive];
    }
    case DEVICE_PAD1: {
        const int sticks[6] = {0, 1, 2, ICON_NONE, ICON_NONE, 3};
        const int icons[8] = {207, 206, 204, 205, 212, 211, 209, 210};
        return icons[sticks[axis] * 2 + is_positive];
    }
    }
    return -1;
}

inline int sub_1402e40e0(unsigned int key) {
    for (KeyIcons::const_iterator entry = g_key_icons.begin(); entry != g_key_icons.end(); ++entry) {
        if (entry->key == static_cast<int>(key)) return entry->icon;
    }
    return ICON_UNKNOWN_KEY;
}

// The icons of the axes without a direction: pads 4 to 7, then pads 0 to 3.
int sub_1402e4180(int axis) {
    const int icons[6] = {203, 203, 208, ICON_NONE, ICON_NONE, 208};
    if (axis >= 6) return ICON_NONE;
    return icons[axis];
}

int sub_1402ec3e0(int axis) {
    const int icons[6] = {13, 13, ICON_NONE, 19, 19, ICON_NONE};
    if (axis >= 6) return ICON_NONE;
    return icons[axis];
}

// The icons of the buttons, in the same order.
int sub_1402e41f0(int button) {
    const int icons[30] = {
        213, 214, 215, 216, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE,
        ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE,
        195, 193, 194, 196, 197, 198, 199, 200,
        222, 221, 201, 202, 223, 220,
    };
    if (button < 0 || button >= 30) return ICON_NONE;
    return icons[button];
}

int sub_1402ec450(int button) {
    const int icons[28] = {
        24, 25, 26, 27, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE,
        ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE, ICON_NONE,
        3, 4, 5, 6, 7, 8, 31, 32,
        11, 12, 9, 10,
    };
    if (button >= 28) return ICON_NONE;
    return icons[button];
}

// The height of an icon.
int sub_1402e42b0(int icon) {
    return dat_141493130[static_cast<unsigned int>(icon)].height;
}

namespace {

inline unsigned int Append(wchar_t* out, const wchar_t* text) {
    const unsigned int length = static_cast<unsigned int>(std::wcslen(text));
    std::memcpy(out, text, length * sizeof(wchar_t));
    return length;
}

// The icons of the actions for the device; null if it has none.
inline const KeyIcons* GetActionIcons(int kind, int device) {
    const KeyIcons* icons;
    const KeyIcons* icons_kind2;
    if (device == DEVICE_KEYBOARD) {
        icons = &g_keyboard_icons;
        icons_kind2 = &g_keyboard_icons_kind2;
    } else if (device == DEVICE_PAD0 || device == DEVICE_PAD1 || device == DEVICE_PAD1_OTHER) {
        icons_kind2 = &g_pad_icons_kind2;
        icons = &g_pad_icons;
    } else {
        return nullptr;
    }
    return kind != 2 ? icons : icons_kind2;
}

}  // namespace

// kind 0: the icon as it is, 1 and 2: the icon of an action.
void sub_1402e4380(int icon, wchar_t* out, unsigned int size, int vspace, int hspace, float scale, int kind) {
    if (kind != 0) {
        if (!g_is_ready) sub_1402e9490();
        InputMgr* input = g_141568158;
        const int type = input->GetCurrentPadType();
        const int device = sub_1402ec3b0(input->GetControlType(), type);
        if (device != s_device || kind != s_kind) {
            s_device = device;
            s_kind = kind;
            sub_1402e7350(device);
        }
        if (const KeyIcons* icons = GetActionIcons(kind, device)) {
            for (KeyIcons::const_iterator entry = icons->begin(); entry != icons->end(); ++entry) {
                if (entry->key == icon) {
                    icon = entry->icon;
                    break;
                }
            }
        }
    }
    const unsigned int width = dat_141493130[static_cast<unsigned int>(icon)].width;
    const unsigned int height = dat_141493130[static_cast<unsigned int>(icon)].height;
    wchar_t number[16];
    unsigned int length = 0;
    length += Append(out + length, s_img_begin);
    length += Append(out + length, s_attributes[0][0]);
    length += Append(out + length, dat_141493130[static_cast<unsigned int>(icon)].source);
    length += Append(out + length, s_attributes[0][1]);
    length += Append(out + length, s_attributes[1][0]);
    const unsigned int scaled = static_cast<unsigned int>(static_cast<float>(size) / height * width + 0.5f);
    sub_1401be840(number, 16, L"%d", static_cast<int>(scaled * scale + 0.5f));
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[1][1]);
    length += Append(out + length, s_attributes[2][0]);
    sub_1401be840(number, 16, L"%d", size);
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[2][1]);
    length += Append(out + length, s_attributes[3][0]);
    sub_1401be840(number, 16, L"%d", hspace);
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[3][1]);
    length += Append(out + length, s_attributes[4][0]);
    sub_1401be840(number, 16, L"%d", vspace);
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[4][1]);
    length += Append(out + length, s_img_end);
    out[length] = L'\0';
}

// The same for a given device (-1: the current one), moved up by half of its size.
void sub_1402e4970(int icon, wchar_t* out, unsigned int size, int hspace, float scale, int kind, int pad_device) {
    if (kind != 0) {
        if (!g_is_ready) sub_1402e9490();
        int device = pad_device;
        if (device < 0) {
            InputMgr* input = g_141568158;
            const int type = input->GetCurrentPadType();
            device = sub_1402ec3b0(input->GetControlType(), type);
        }
        if (device != s_device || kind != s_kind) {
            s_device = device;
            s_kind = kind;
            sub_1402e7350(device);
        }
        if (const KeyIcons* icons = GetActionIcons(kind, device)) {
            for (KeyIcons::const_iterator entry = icons->begin(); entry != icons->end(); ++entry) {
                if (entry->key == icon) {
                    icon = entry->icon;
                    break;
                }
            }
        }
    }
    const unsigned int width = dat_141493130[static_cast<unsigned int>(icon)].width;
    const unsigned int height = dat_141493130[static_cast<unsigned int>(icon)].height;
    wchar_t number[16];
    unsigned int length = 0;
    length += Append(out + length, s_img_begin);
    length += Append(out + length, s_attributes[0][0]);
    length += Append(out + length, dat_141493130[static_cast<unsigned int>(icon)].source);
    length += Append(out + length, s_attributes[0][1]);
    length += Append(out + length, s_attributes[1][0]);
    const unsigned int scaled = static_cast<unsigned int>(static_cast<float>(size) / height * width + 0.5f);
    sub_1401be840(number, 16, L"%d", static_cast<int>(scaled * scale + 0.5f));
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[1][1]);
    length += Append(out + length, s_attributes[2][0]);
    sub_1401be840(number, 16, L"%d", size);
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[2][1]);
    length += Append(out + length, s_attributes[3][0]);
    sub_1401be840(number, 16, L"%d", hspace);
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[3][1]);
    length += Append(out + length, s_attributes[4][0]);
    sub_1401be840(number, 16, L"%d", -static_cast<int>((size - 1) / 2));
    length += Append(out + length, number);
    length += Append(out + length, s_attributes[4][1]);
    if (sub_1402b9cf0()) {
        length += Append(out + length, s_img_end_raised);
    } else {
        length += Append(out + length, s_img_end);
    }
    out[length] = L'\0';
}

std::wstring sub_1402e42c0(int icon, unsigned int size, int vspace, int hspace, float scale, int kind) {
    wchar_t* text = XG_NEW wchar_t[0x200];
    sub_1402e4380(icon, text, size, vspace, hspace, scale, kind);
    std::wstring result(text);
    delete[] text;
    return result;
}

std::wstring sub_1402e48b0(int icon, unsigned int size, int hspace, float scale, int kind, int device) {
    wchar_t* text = XG_NEW wchar_t[0x200];
    sub_1402e4970(icon, text, size, hspace, scale, kind, device);
    std::wstring result(text);
    delete[] text;
    return result;
}

std::wstring sub_1402e4830(int icon) {
    return sub_1402e48b0(icon, 32, 4, 1.0f, 2, -1);
}

std::wstring sub_1402e4870(int icon, int kind) {
    return sub_1402e48b0(icon, 32, 4, 1.0f, kind, -1);
}

// The icon of one action on all three devices, with a slash between them.
std::wstring sub_1402e4eb0(unsigned int size, int hspace, float scale, int arg4) {
    std::wstring result(L"");
    int icon = 0x20;
    for (int device = DEVICE_PAD0; device <= DEVICE_KEYBOARD; ++device) {
        wchar_t* text = XG_NEW wchar_t[0x200];
        if (device == DEVICE_KEYBOARD && arg4) icon = 0x22;
        sub_1402e4970(icon, text, size, hspace, scale, 2, device);
        result += text;
        if (device != DEVICE_KEYBOARD) result += L"/";
        delete[] text;
    }
    return result;
}

int sub_1402e5080(int action) {
    InputMgr* input = g_141568158;
    InputMgr::KeyConfig scan;
    InputMgr::KeyConfig keys;
    input->ReadScanKeys(0, scan);
    input->ConvertScanToVirtual(scan.keys, keys.keys);
    return sub_1402e40e0(keys.keys[action]);
}

int sub_1402e5120(int action, int pad) {
    InputMgr* input = g_141568158;
    const int kind = InputMgr::GetPadKind(pad);
    const int type = input->GetPadType(pad);
    InputMgr::PadConfig config;
    input->GetDefaultPadConfig(config, pad);
    const int button = config.buttons[action];
    switch (sub_1402ec3b0(kind, type)) {
    case DEVICE_PAD0:
        return sub_1402ec450(button);
    case DEVICE_PAD1:
        return sub_1402e41f0(button);
    case DEVICE_PAD1_OTHER:
        return sub_1402e40e0(button + 0x100);
    default:
        return sub_1402e40e0(button);
    }
}

const wchar_t* sub_1402e5260(const wchar_t* text, int size, int arg3, int arg4, int arg5) {
    return sub_1402e5280(text, size, arg3, arg4, arg5, 2);
}

const wchar_t* sub_1402e9460(const wchar_t* text, int size) {
    return sub_1402e5280(text, size, 1, -1, -1, 1);
}

// Replaces every place of a text.
std::wstring sub_1402e92f0(std::wstring text, const std::wstring& from, const std::wstring& to) {
    std::size_t place = 0;
    while ((place = text.find(from, place)) != std::wstring::npos) {
        text.replace(place, from.length(), to);
        place += to.length();
    }
    return text;
}

}}}  // namespace XG::Game::Common
