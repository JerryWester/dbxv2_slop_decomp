#include <windows.h>
#include <cstring>
#include <cwchar>
#include <stdexcept>  // std::wstring without <string>, see docs/matching_idioms.md
#include <utility>
#include <vector>

#include "Drv/Pad/Capabilities.h"
#include "Game/Common/InputMgr.h"
#include "Game/Lobby/CLobbyTutorial.h"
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

    void Set(const wchar_t* new_source, unsigned int new_width, unsigned int new_height) {
        source = new_source;
        width = new_width;
        height = new_height;
    }
};

typedef std::pair<int, int> KeyIcon;  // the action or key, the icon
typedef std::vector<KeyIcon> KeyIcons;

// The marks; without an entry below the action has the number of the mark plus 3.
const wchar_t* s_marks[] = {  // 0x141494980
    L"[BTN_1]", L"[BTN_2]", L"[BTN_3]", L"[BTN_4]", L"[L1]", L"[R1]",
    L"[L2]", L"[R2]", L"[L3]", L"[R3]", L"[LS_N]", L"[LS_D]",
    L"[LS_L]", L"[LS_R]", L"[RS_N]", L"[BTN_U]", L"[BTN_D]", L"[BTN_L]",
    L"[BTN_R]", L"[BTN_UD]", L"[BTN_LR]", L"[BTN_N]", L"[SELECT]", L"[START]",
    L"[OK]", L"[CANCEL]", L"[L2_1]", L"[L2_2]", L"[RS_N_1]", L"[RS_N_2]",
    L"[LS_U]", L"[CYCLE_TARGET]",
};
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

extern Icon dat_141493130[];  // the icons with their sizes, not written out here

bool g_is_ready;  // 0x141582ee8, whether 0x1402e9490 has run. GUESS: all names here
// Which icon an action has; made by 0x1402e7350. The last one has all keys.
KeyIcons g_keyboard_icons_kind2;  // 0x141582ef0
KeyIcons g_keyboard_icons;        // 0x141582f08
KeyIcons g_pad_icons_kind2;       // 0x141582f20
KeyIcons g_pad_icons;             // 0x141582f38
KeyIcons g_key_icons;             // 0x141582f50

const wchar_t* sub_1402e5280(const wchar_t* text, int size, int arg3, int arg4, int arg5, int kind);
std::wstring sub_1402e92f0(std::wstring text, const std::wstring& from, const std::wstring& to);

int sub_1401be840(wchar_t* out, std::size_t count, const wchar_t* format, ...);  // swprintf
int sub_1403c2b90();  // not identified
int sub_1402b9cf0();  // whether dat_141582d04 is 8..10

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
        if (entry->first == static_cast<int>(key)) return entry->second;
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

// Icons of keys with a name depend on the layout of the keyboard: the last two
// digits of its name are the language.
void sub_1402eb760() {
    wchar_t layout[KL_NAMELENGTH];
    GetKeyboardLayoutNameW(layout);
    if (std::wcsstr(layout, L"0C") != layout + 6) {
        if (std::wcsstr(layout, L"10") != layout + 6) {
            if (std::wcsstr(layout, L"07") != layout + 6) {
                if (std::wcsstr(layout, L"0A") != layout + 6) {
                    if (std::wcsstr(layout, L"15") == layout + 6) {  // Polish
                        dat_141493130[245].Set(L"kb_space_pol", 105, 42);
                    }
                } else {  // Spanish
                    dat_141493130[232].Set(L"kb_backspace_esp", 84, 42);
                    dat_141493130[236].Set(L"kb_enter_esp", 73, 42);
                    dat_141493130[239].Set(L"kb_shift_esp", 55, 42);
                    dat_141493130[242].Set(L"kb_pausa_esp", 74, 42);
                    dat_141493130[243].Set(L"kb_capslock_esp", 42, 42);
                    dat_141493130[245].Set(L"kb_space_esp", 105, 42);
                    dat_141493130[246].Set(L"kb_pageup_esp", 42, 42);
                    dat_141493130[247].Set(L"kb_pagedown_esp", 42, 42);
                    dat_141493130[248].Set(L"kb_end_esp", 46, 42);
                    dat_141493130[249].Set(L"kb_home_esp", 69, 42);
                    dat_141493130[255].Set(L"kb_ins_esp", 46, 42);
                    dat_141493130[256].Set(L"kb_del_esp", 48, 42);
                    dat_141493130[325].Set(L"kb_numlock_esp", 42, 42);
                    dat_141493130[326].Set(L"kb_scrolllock_esp", 44, 42);
                    dat_141493130[327].Set(L"kb_equal_esp", 42, 42);
                    dat_141493130[328].Set(L"kb_lshift_esp", 55, 42);
                    dat_141493130[329].Set(L"kb_rshift_esp", 55, 42);
                    dat_141493130[333].Set(L"kb_ralt_esp", 67, 42);
                    dat_141493130[334].Set(L"kb_semicolon_esp", 42, 42);
                    dat_141493130[339].Set(L"kb_slash_esp", 42, 42);
                    dat_141493130[340].Set(L"kb_tilde_esp", 42, 42);
                    dat_141493130[341].Set(L"kb_leftbracket_esp", 42, 42);
                    dat_141493130[343].Set(L"kb_rightbracket_esp", 42, 42);
                    dat_141493130[344].Set(L"kb_apostrophe_esp", 42, 42);
                }
            } else {  // German
                dat_141493130[232].Set(L"kb_backspace_ger", 82, 42);
                dat_141493130[239].Set(L"kb_shift_ger", 55, 42);
                dat_141493130[240].Set(L"kb_ctrl_ger", 57, 42);
                dat_141493130[243].Set(L"kb_capslock_ger", 84, 42);
                dat_141493130[245].Set(L"kb_space_ger", 105, 42);
                dat_141493130[246].Set(L"kb_pageup_ger", 50, 42);
                dat_141493130[247].Set(L"kb_pagedown_ger", 50, 42);
                dat_141493130[248].Set(L"kb_end_ger", 64, 42);
                dat_141493130[249].Set(L"kb_home_ger", 70, 42);
                dat_141493130[255].Set(L"kb_ins_ger", 65, 42);
                dat_141493130[256].Set(L"kb_del_ger", 48, 42);
                dat_141493130[327].Set(L"kb_equal_ger", 42, 42);
                dat_141493130[328].Set(L"kb_lshift_ger", 55, 42);
                dat_141493130[329].Set(L"kb_rshift_ger", 55, 42);
                dat_141493130[330].Set(L"kb_lctrl_ger", 53, 42);
                dat_141493130[331].Set(L"kb_rctrl_ger", 53, 42);
                dat_141493130[333].Set(L"kb_ralt_ger", 67, 42);
                dat_141493130[334].Set(L"kb_semicolon_ger", 42, 42);
                dat_141493130[337].Set(L"kb_dash_ger", 42, 42);
                dat_141493130[339].Set(L"kb_slash_ger", 42, 42);
                dat_141493130[340].Set(L"kb_tilde_ger", 42, 42);
                dat_141493130[341].Set(L"kb_leftbracket_ger", 42, 42);
                dat_141493130[342].Set(L"kb_backslash_ger", 42, 42);
                dat_141493130[343].Set(L"kb_rightbracket_ger", 42, 42);
                dat_141493130[344].Set(L"kb_apostrophe_ger", 42, 42);
            }
        } else {  // Italian
            dat_141493130[232].Set(L"kb_backspace_ita", 84, 42);
            dat_141493130[236].Set(L"kb_enter_ita", 73, 42);
            dat_141493130[239].Set(L"kb_shift_ita", 55, 42);
            dat_141493130[243].Set(L"kb_capslock_ita", 84, 42);
            dat_141493130[245].Set(L"kb_space_ita", 105, 42);
            dat_141493130[246].Set(L"kb_pageup_ita", 50, 42);
            dat_141493130[247].Set(L"kb_pagedown_ita", 50, 42);
            dat_141493130[248].Set(L"kb_end_ita", 57, 42);
            dat_141493130[249].Set(L"kb_home_ita", 42, 42);
            dat_141493130[256].Set(L"kb_del_ita", 48, 42);
            dat_141493130[325].Set(L"kb_numlock_ita", 42, 42);
            dat_141493130[327].Set(L"kb_equal_ita", 42, 42);
            dat_141493130[328].Set(L"kb_lshift_ita", 55, 42);
            dat_141493130[329].Set(L"kb_rshift_ita", 55, 42);
            dat_141493130[333].Set(L"kb_ralt_ita", 67, 42);
            dat_141493130[334].Set(L"kb_semicolon_ita", 42, 42);
            dat_141493130[339].Set(L"kb_slash_ita", 42, 42);
            dat_141493130[340].Set(L"kb_tilde_ita", 42, 42);
            dat_141493130[341].Set(L"kb_leftbracket_ita", 42, 42);
            dat_141493130[343].Set(L"kb_rightbracket_ita", 42, 42);
            dat_141493130[344].Set(L"kb_apostrophe_ita", 42, 42);
            dat_141493130[346].Set(L"kb_less_fra", 42, 42);
        }
    } else {  // French
        dat_141493130[232].Set(L"kb_backspace_fra", 84, 42);
        dat_141493130[236].Set(L"kb_enter_fra", 79, 42);
        dat_141493130[239].Set(L"kb_shift_fra", 55, 42);
        dat_141493130[243].Set(L"kb_capslock_fra", 84, 42);
        dat_141493130[244].Set(L"kb_esc_fra", 74, 42);
        dat_141493130[245].Set(L"kb_space_fra", 105, 42);
        dat_141493130[246].Set(L"kb_pageup_fra", 42, 42);
        dat_141493130[247].Set(L"kb_pagedown_fra", 42, 42);
        dat_141493130[248].Set(L"kb_end_fra", 46, 42);
        dat_141493130[249].Set(L"kb_home_fra", 42, 42);
        dat_141493130[255].Set(L"kb_ins_fra", 65, 42);
        dat_141493130[256].Set(L"kb_del_fra", 48, 42);
        dat_141493130[325].Set(L"kb_numlock_fra", 42, 42);
        dat_141493130[328].Set(L"kb_lshift_fra", 55, 42);
        dat_141493130[329].Set(L"kb_rshift_fra", 55, 42);
        dat_141493130[333].Set(L"kb_ralt_fra", 67, 42);
        dat_141493130[334].Set(L"kb_semicolon_fra", 42, 42);
        dat_141493130[337].Set(L"kb_dash_fra", 42, 42);
        dat_141493130[338].Set(L"kb_dot_fra", 42, 42);
        dat_141493130[339].Set(L"kb_slash_fra", 42, 42);
        dat_141493130[340].Set(L"kb_tilde_fra", 42, 42);
        dat_141493130[341].Set(L"kb_leftbracket_fra", 42, 42);
        dat_141493130[342].Set(L"kb_backslash_fra", 42, 42);
        dat_141493130[343].Set(L"kb_rightbracket_fra", 42, 42);
        dat_141493130[344].Set(L"kb_apostrophe_fra", 42, 42);
        dat_141493130[345].Set(L"kb_exclamation_fra", 42, 42);
        dat_141493130[346].Set(L"kb_less_fra", 42, 42);
    }
}

// Makes the tables of the actions for a device; -1: the pad in use.
void sub_1402e7350(int device) {
    int pad_index = InputMgr::GetInstancePtr()->GetCurrentPad();
    if (device != InputMgr::GetInstancePtr()->GetControlType()) pad_index = device == DEVICE_PAD1 ? 4 : 0;
    unsigned int scan[InputMgr::KEY_NUM];  // plain arrays, as the place of the pad settings in the frame shows
    unsigned int keys[InputMgr::KEY_NUM];
    InputMgr::GetInstancePtr()->ReadScanKeys(0, *reinterpret_cast<InputMgr::KeyConfig*>(scan));
    InputMgr::GetInstancePtr()->ConvertScanToVirtual(scan, keys);
    InputMgr::PadConfig config = InputMgr::GetInstancePtr()->GetSavedPadConfig(0, pad_index);
    InputMgr::PadConfig defaults;
    InputMgr::GetInstancePtr()->GetDefaultPadConfig(defaults, pad_index);

    g_keyboard_icons.clear();
    g_keyboard_icons.push_back(std::make_pair(0x3, sub_1402e40e0(keys[7])));
    g_keyboard_icons.push_back(std::make_pair(0x4, sub_1402e40e0(keys[6])));
    g_keyboard_icons.push_back(std::make_pair(0x5, sub_1402e40e0(keys[4])));
    g_keyboard_icons.push_back(std::make_pair(0x6, sub_1402e40e0(keys[5])));
    g_keyboard_icons.push_back(std::make_pair(0x7, sub_1402e40e0(keys[8])));
    g_keyboard_icons.push_back(std::make_pair(0x8, sub_1402e40e0(keys[11])));
    g_keyboard_icons.push_back(std::make_pair(0x9, sub_1402e40e0(keys[10])));
    g_keyboard_icons.push_back(std::make_pair(0xa, sub_1402e40e0(keys[13])));
    g_keyboard_icons.push_back(std::make_pair(0xb, sub_1402e40e0(keys[9])));
    g_keyboard_icons.push_back(std::make_pair(0xc, sub_1402e40e0(keys[19])));
    g_keyboard_icons.push_back(std::make_pair(0x184, sub_1402e40e0(keys[19])));
    g_keyboard_icons.push_back(std::make_pair(0x182, sub_1402e40e0(keys[19])));
    g_keyboard_icons.push_back(std::make_pair(0x183, sub_1402e40e0(keys[19])));
    g_keyboard_icons.push_back(std::make_pair(0xd, sub_1402e40e0(keys[0])));
    g_keyboard_icons.push_back(std::make_pair(0x11, sub_1402e40e0(keys[1])));
    g_keyboard_icons.push_back(std::make_pair(0xe, sub_1402e40e0(keys[2])));
    g_keyboard_icons.push_back(std::make_pair(0x10, sub_1402e40e0(keys[3])));
    g_keyboard_icons.push_back(std::make_pair(0xf, sub_1402e40e0(keys[0])));
    g_keyboard_icons.push_back(std::make_pair(0x12, sub_1402e40e0(keys[16])));
    g_keyboard_icons.push_back(std::make_pair(0x13, 234));
    g_keyboard_icons.push_back(std::make_pair(0x18, sub_1402e40e0(keys[16])));
    g_keyboard_icons.push_back(std::make_pair(0x19, sub_1402e40e0(keys[18])));
    g_keyboard_icons.push_back(std::make_pair(0x1a, sub_1402e40e0(keys[15])));
    g_keyboard_icons.push_back(std::make_pair(0x1b, sub_1402e40e0(keys[17])));
    g_keyboard_icons.push_back(std::make_pair(0x1c, sub_1402e40e0(keys[10])));
    g_keyboard_icons.push_back(std::make_pair(0x1d, sub_1402e40e0(keys[12])));
    g_keyboard_icons.push_back(std::make_pair(0x1e, sub_1402e40e0(keys[14])));
    g_keyboard_icons.push_back(std::make_pair(0x1f, sub_1402e40e0(keys[20])));
    g_keyboard_icons.push_back(std::make_pair(0x20, 244));
    g_keyboard_icons.push_back(std::make_pair(0x21, 236));
    g_keyboard_icons.push_back(std::make_pair(0x22, 244));
    g_keyboard_icons.push_back(std::make_pair(0x181, 232));
    if (device == DEVICE_KEYBOARD) return;

    if (device < 0) {
        if (Drv::Pad::GetCapabilities(pad_index).type == 4 || Drv::Pad::GetCapabilities(pad_index).type == 5) {
            device = DEVICE_PAD1;
        } else {
            device = pad_index < 4 ? DEVICE_PAD0 : DEVICE_PAD1_OTHER;
        }
    }
    for (int i = 0; i < 2; ++i) {
        KeyIcons& icons = i != 1 ? g_pad_icons : g_pad_icons_kind2;
        const InputMgr::PadConfig& pad = i != 1 ? config : defaults;
        icons.clear();
        if (device == DEVICE_PAD1) {
            icons.push_back(std::make_pair(0x3, sub_1402e41f0(pad.buttons[3])));
            icons.push_back(std::make_pair(0x4, sub_1402e41f0(pad.buttons[2])));
            icons.push_back(std::make_pair(0x5, sub_1402e41f0(pad.buttons[0])));
            icons.push_back(std::make_pair(0x6, sub_1402e41f0(pad.buttons[1])));
            icons.push_back(std::make_pair(0x7, sub_1402e41f0(pad.buttons[4])));
            icons.push_back(std::make_pair(0x8, sub_1402e41f0(pad.buttons[8])));
            icons.push_back(std::make_pair(0x9, sub_1402e41f0(pad.buttons[6])));
            icons.push_back(std::make_pair(0xa, sub_1402e41f0(pad.buttons[7])));
            icons.push_back(std::make_pair(0xb, sub_1402e41f0(pad.buttons[5])));
            icons.push_back(std::make_pair(0xc, sub_1402e41f0(pad.buttons[13])));
            icons.push_back(std::make_pair(0x184, sub_1402e41f0(pad.buttons[13])));
            icons.push_back(std::make_pair(0x182, sub_1402e41f0(pad.buttons[13])));
            icons.push_back(std::make_pair(0x183, sub_1402e41f0(pad.buttons[13])));
            icons.push_back(std::make_pair(0x12, sub_1402e41f0(pad.buttons[10])));
            if (i == 0) {
                icons.push_back(std::make_pair(0x18, sub_1402e41f0(pad.buttons[10])));
                icons.push_back(std::make_pair(0x19, sub_1402e41f0(pad.buttons[12])));
                icons.push_back(std::make_pair(0x1a, sub_1402e41f0(pad.buttons[9])));
                icons.push_back(std::make_pair(0x1b, sub_1402e41f0(pad.buttons[11])));
            } else {
                icons.push_back(std::make_pair(0x18, 213));
                icons.push_back(std::make_pair(0x19, 214));
                icons.push_back(std::make_pair(0x1a, 215));
                icons.push_back(std::make_pair(0x1b, 216));
                icons.push_back(std::make_pair(0x1d, 29));
            }
            icons.push_back(std::make_pair(0x1c, 217));
            icons.push_back(std::make_pair(0x1d, 208));
            icons.push_back(std::make_pair(0x1e, sub_1402e41f0(pad.buttons[3])));
            icons.push_back(std::make_pair(0x1f, sub_1402e41f0(pad.buttons[14])));
            if (i == 0) {
                icons.push_back(std::make_pair(0x20, sub_1402e41f0(pad.buttons[15])));
            } else {
                icons.push_back(std::make_pair(0x20, 221));
            }
            icons.push_back(std::make_pair(0x21, 193));
            icons.push_back(std::make_pair(0x22, 194));
            icons.push_back(std::make_pair(0x181, 194));
            icons.push_back(std::make_pair(0xd, sub_1402e4180(pad.axes[1].index)));
            icons.push_back(std::make_pair(0x13, sub_1402e4180(pad.axes[2].index)));
        } else if (device == DEVICE_PAD0) {
            icons.push_back(std::make_pair(0x3, sub_1402ec450(pad.buttons[3])));
            icons.push_back(std::make_pair(0x4, sub_1402ec450(pad.buttons[2])));
            icons.push_back(std::make_pair(0x5, sub_1402ec450(pad.buttons[0])));
            icons.push_back(std::make_pair(0x6, sub_1402ec450(pad.buttons[1])));
            icons.push_back(std::make_pair(0x7, sub_1402ec450(pad.buttons[4])));
            icons.push_back(std::make_pair(0x8, sub_1402ec450(pad.buttons[8])));
            icons.push_back(std::make_pair(0x9, sub_1402ec450(pad.buttons[6])));
            icons.push_back(std::make_pair(0xa, sub_1402ec450(pad.buttons[7])));
            icons.push_back(std::make_pair(0xb, sub_1402ec450(pad.buttons[5])));
            icons.push_back(std::make_pair(0xc, sub_1402ec450(pad.buttons[13])));
            icons.push_back(std::make_pair(0x184, sub_1402ec450(pad.buttons[13])));
            icons.push_back(std::make_pair(0x182, sub_1402ec450(pad.buttons[13])));
            icons.push_back(std::make_pair(0x183, sub_1402ec450(pad.buttons[13])));
            icons.push_back(std::make_pair(0x12, sub_1402ec450(pad.buttons[10])));
            if (i == 0) {
                icons.push_back(std::make_pair(0x18, sub_1402ec450(pad.buttons[10])));
                icons.push_back(std::make_pair(0x19, sub_1402ec450(pad.buttons[12])));
                icons.push_back(std::make_pair(0x1a, sub_1402ec450(pad.buttons[9])));
                icons.push_back(std::make_pair(0x1b, sub_1402ec450(pad.buttons[11])));
            } else {
                icons.push_back(std::make_pair(0x18, 24));
                icons.push_back(std::make_pair(0x19, 25));
                icons.push_back(std::make_pair(0x1a, 26));
                icons.push_back(std::make_pair(0x1b, 27));
                icons.push_back(std::make_pair(0x1d, 29));
            }
            icons.push_back(std::make_pair(0x1c, 28));
            icons.push_back(std::make_pair(0x1d, 19));
            icons.push_back(std::make_pair(0x1e, sub_1402ec450(pad.buttons[3])));
            icons.push_back(std::make_pair(0x1f, sub_1402ec450(pad.buttons[14])));
            if (i == 0) {
                icons.push_back(std::make_pair(0x20, sub_1402ec450(pad.buttons[15])));
            } else {
                icons.push_back(std::make_pair(0x20, 32));
            }
            icons.push_back(std::make_pair(0x21, 3));
            icons.push_back(std::make_pair(0x22, 4));
            icons.push_back(std::make_pair(0x181, 4));
            icons.push_back(std::make_pair(0xd, sub_1402ec3e0(pad.axes[1].index)));
            icons.push_back(std::make_pair(0x13, sub_1402ec3e0(pad.axes[2].index)));
        } else {
            icons.push_back(std::make_pair(0x3, sub_1402e40e0(pad.buttons[3] + 0x100)));
            icons.push_back(std::make_pair(0x4, sub_1402e40e0(pad.buttons[2] + 0x100)));
            icons.push_back(std::make_pair(0x5, sub_1402e40e0(pad.buttons[0] + 0x100)));
            icons.push_back(std::make_pair(0x6, sub_1402e40e0(pad.buttons[1] + 0x100)));
            icons.push_back(std::make_pair(0x7, sub_1402e40e0(pad.buttons[4] + 0x100)));
            icons.push_back(std::make_pair(0x8, sub_1402e40e0(pad.buttons[8] + 0x100)));
            icons.push_back(std::make_pair(0x9, sub_1402e40e0(pad.buttons[6] + 0x100)));
            icons.push_back(std::make_pair(0xa, sub_1402e40e0(pad.buttons[7] + 0x100)));
            icons.push_back(std::make_pair(0xb, sub_1402e40e0(pad.buttons[5] + 0x100)));
            icons.push_back(std::make_pair(0xc, sub_1402e40e0(pad.buttons[13] + 0x100)));
            icons.push_back(std::make_pair(0x184, sub_1402e40e0(pad.buttons[13] + 0x100)));
            icons.push_back(std::make_pair(0x182, sub_1402e40e0(pad.buttons[13] + 0x100)));
            icons.push_back(std::make_pair(0x183, sub_1402e40e0(pad.buttons[13] + 0x100)));
            icons.push_back(std::make_pair(0x12, sub_1402e40e0(pad.buttons[10] + 0x100)));
            if (i == 0) {
                icons.push_back(std::make_pair(0x18, sub_1402e40e0(pad.buttons[10] + 0x100)));
                icons.push_back(std::make_pair(0x19, sub_1402e40e0(pad.buttons[12] + 0x100)));
                icons.push_back(std::make_pair(0x1a, sub_1402e40e0(pad.buttons[9] + 0x100)));
                icons.push_back(std::make_pair(0x1b, sub_1402e40e0(pad.buttons[11] + 0x100)));
            } else {
                icons.push_back(std::make_pair(0x18, 347));
                icons.push_back(std::make_pair(0x19, 348));
                icons.push_back(std::make_pair(0x1a, 349));
                icons.push_back(std::make_pair(0x1b, 13));
                icons.push_back(std::make_pair(0x1d, 13));
            }
            icons.push_back(std::make_pair(0x1c, sub_1402e40e0(pad.buttons[3] + 0x100)));
            icons.push_back(std::make_pair(0x1d, 19));
            icons.push_back(std::make_pair(0x1e, sub_1402e40e0(pad.buttons[3] + 0x100)));
            icons.push_back(std::make_pair(0x1f, sub_1402e40e0(pad.buttons[14] + 0x100)));
            if (i == 0) {
                icons.push_back(std::make_pair(0x20, sub_1402e40e0(pad.buttons[15] + 0x100)));
            } else {
                icons.push_back(std::make_pair(0x20, 360));
            }
            icons.push_back(std::make_pair(0x21, 352));
            icons.push_back(std::make_pair(0x22, 353));
            icons.push_back(std::make_pair(0x181, 353));
            icons.push_back(std::make_pair(0xd, 13));
            icons.push_back(std::make_pair(0x13, 19));
        }
        {
            const int& scale = i == 1 ? defaults.axes[1].scale : config.axes[1].scale;
            const int& axis = i == 1 ? defaults.axes[1].index : config.axes[1].index;
            icons.emplace_back(0xf, sub_1402e3fc0(axis, scale, device));
            icons.emplace_back(0x11, sub_1402e3fc0(axis, -scale, device));
        }
        {
            const int& scale = i == 1 ? defaults.axes[0].scale : config.axes[0].scale;
            const int& axis = i == 1 ? defaults.axes[0].index : config.axes[0].index;
            icons.emplace_back(0xe, sub_1402e3fc0(axis, scale, device));
            icons.emplace_back(0x10, sub_1402e3fc0(axis, -scale, device));
        }
        {
            const int& scale = i == 1 ? defaults.axes[3].scale : config.axes[3].scale;
            const int& axis = i == 1 ? defaults.axes[3].index : config.axes[3].index;
            icons.emplace_back(0x15, sub_1402e3fc0(axis, scale, device));
            icons.emplace_back(0x17, sub_1402e3fc0(axis, -scale, device));
        }
        {
            const int& scale = i == 1 ? defaults.axes[2].scale : config.axes[2].scale;
            const int& axis = i == 1 ? defaults.axes[2].index : config.axes[2].index;
            icons.emplace_back(0x14, sub_1402e3fc0(axis, scale, device));
            icons.emplace_back(0x16, sub_1402e3fc0(axis, -scale, device));
        }
    }
}

// Makes the tables once: the icons of all keys and those of the actions that
// do not depend on the settings.
void sub_1402e9490() {
    sub_1402eb760();
    g_key_icons.clear();
    g_key_icons.push_back(KeyIcon(0x1, 225));
    g_key_icons.push_back(KeyIcon(0x2, 226));
    g_key_icons.push_back(KeyIcon(0x3, 227));
    g_key_icons.push_back(KeyIcon(0x4, 228));
    g_key_icons.push_back(KeyIcon(0x5, 229));
    g_key_icons.push_back(KeyIcon(0x6, 230));
    g_key_icons.push_back(KeyIcon(0x7, 231));
    g_key_icons.push_back(KeyIcon(0x8, 232));
    g_key_icons.push_back(KeyIcon(0x9, 233));
    g_key_icons.push_back(KeyIcon(0xa, 234));
    g_key_icons.push_back(KeyIcon(0xc, 235));
    g_key_icons.push_back(KeyIcon(0xd, 236));
    g_key_icons.push_back(KeyIcon(0xe, 237));
    g_key_icons.push_back(KeyIcon(0xf, 238));
    g_key_icons.push_back(KeyIcon(0x10, 239));
    g_key_icons.push_back(KeyIcon(0x11, 240));
    g_key_icons.push_back(KeyIcon(0x12, 241));
    g_key_icons.push_back(KeyIcon(0x13, 242));
    g_key_icons.push_back(KeyIcon(0x14, 243));
    g_key_icons.push_back(KeyIcon(0x1b, 244));
    g_key_icons.push_back(KeyIcon(0x20, 245));
    g_key_icons.push_back(KeyIcon(0x21, 246));
    g_key_icons.push_back(KeyIcon(0x22, 247));
    g_key_icons.push_back(KeyIcon(0x23, 248));
    g_key_icons.push_back(KeyIcon(0x24, 249));
    g_key_icons.push_back(KeyIcon(0x25, 250));
    g_key_icons.push_back(KeyIcon(0x26, 251));
    g_key_icons.push_back(KeyIcon(0x27, 252));
    g_key_icons.push_back(KeyIcon(0x28, 253));
    g_key_icons.push_back(KeyIcon(0x2c, 254));
    g_key_icons.push_back(KeyIcon(0x2d, 255));
    g_key_icons.push_back(KeyIcon(0x2e, 256));
    g_key_icons.push_back(KeyIcon(0x30, 257));
    g_key_icons.push_back(KeyIcon(0x31, 258));
    g_key_icons.push_back(KeyIcon(0x32, 259));
    g_key_icons.push_back(KeyIcon(0x33, 260));
    g_key_icons.push_back(KeyIcon(0x34, 261));
    g_key_icons.push_back(KeyIcon(0x35, 262));
    g_key_icons.push_back(KeyIcon(0x36, 263));
    g_key_icons.push_back(KeyIcon(0x37, 264));
    g_key_icons.push_back(KeyIcon(0x38, 265));
    g_key_icons.push_back(KeyIcon(0x39, 266));
    g_key_icons.push_back(KeyIcon(0x41, 267));
    g_key_icons.push_back(KeyIcon(0x42, 268));
    g_key_icons.push_back(KeyIcon(0x43, 269));
    g_key_icons.push_back(KeyIcon(0x44, 270));
    g_key_icons.push_back(KeyIcon(0x45, 271));
    g_key_icons.push_back(KeyIcon(0x46, 272));
    g_key_icons.push_back(KeyIcon(0x47, 273));
    g_key_icons.push_back(KeyIcon(0x48, 274));
    g_key_icons.push_back(KeyIcon(0x49, 275));
    g_key_icons.push_back(KeyIcon(0x4a, 276));
    g_key_icons.push_back(KeyIcon(0x4b, 277));
    g_key_icons.push_back(KeyIcon(0x4c, 278));
    g_key_icons.push_back(KeyIcon(0x4d, 279));
    g_key_icons.push_back(KeyIcon(0x4e, 280));
    g_key_icons.push_back(KeyIcon(0x4f, 281));
    g_key_icons.push_back(KeyIcon(0x50, 282));
    g_key_icons.push_back(KeyIcon(0x51, 283));
    g_key_icons.push_back(KeyIcon(0x52, 284));
    g_key_icons.push_back(KeyIcon(0x53, 285));
    g_key_icons.push_back(KeyIcon(0x54, 286));
    g_key_icons.push_back(KeyIcon(0x55, 287));
    g_key_icons.push_back(KeyIcon(0x56, 288));
    g_key_icons.push_back(KeyIcon(0x57, 289));
    g_key_icons.push_back(KeyIcon(0x58, 290));
    g_key_icons.push_back(KeyIcon(0x59, 291));
    g_key_icons.push_back(KeyIcon(0x5a, 292));
    g_key_icons.push_back(KeyIcon(0x5b, 293));
    g_key_icons.push_back(KeyIcon(0x5c, 294));
    g_key_icons.push_back(KeyIcon(0x5d, 295));
    g_key_icons.push_back(KeyIcon(0x5f, 296));
    g_key_icons.push_back(KeyIcon(0x60, 297));
    g_key_icons.push_back(KeyIcon(0x61, 298));
    g_key_icons.push_back(KeyIcon(0x62, 299));
    g_key_icons.push_back(KeyIcon(0x63, 300));
    g_key_icons.push_back(KeyIcon(0x64, 301));
    g_key_icons.push_back(KeyIcon(0x65, 302));
    g_key_icons.push_back(KeyIcon(0x66, 303));
    g_key_icons.push_back(KeyIcon(0x67, 304));
    g_key_icons.push_back(KeyIcon(0x68, 305));
    g_key_icons.push_back(KeyIcon(0x69, 306));
    g_key_icons.push_back(KeyIcon(0x6a, 307));
    g_key_icons.push_back(KeyIcon(0x6b, 308));
    g_key_icons.push_back(KeyIcon(0x6c, 309));
    g_key_icons.push_back(KeyIcon(0x6d, 310));
    g_key_icons.push_back(KeyIcon(0x6e, 311));
    g_key_icons.push_back(KeyIcon(0x6f, 312));
    g_key_icons.push_back(KeyIcon(0x70, 313));
    g_key_icons.push_back(KeyIcon(0x71, 314));
    g_key_icons.push_back(KeyIcon(0x72, 315));
    g_key_icons.push_back(KeyIcon(0x73, 316));
    g_key_icons.push_back(KeyIcon(0x74, 317));
    g_key_icons.push_back(KeyIcon(0x75, 318));
    g_key_icons.push_back(KeyIcon(0x76, 319));
    g_key_icons.push_back(KeyIcon(0x77, 320));
    g_key_icons.push_back(KeyIcon(0x78, 321));
    g_key_icons.push_back(KeyIcon(0x79, 322));
    g_key_icons.push_back(KeyIcon(0x7a, 323));
    g_key_icons.push_back(KeyIcon(0x7b, 324));
    g_key_icons.push_back(KeyIcon(0x90, 325));
    g_key_icons.push_back(KeyIcon(0x91, 326));
    g_key_icons.push_back(KeyIcon(0x9b, 327));
    g_key_icons.push_back(KeyIcon(0xa0, 328));
    g_key_icons.push_back(KeyIcon(0xa1, 329));
    g_key_icons.push_back(KeyIcon(0xa2, 330));
    g_key_icons.push_back(KeyIcon(0xa3, 331));
    g_key_icons.push_back(KeyIcon(0xa4, 332));
    g_key_icons.push_back(KeyIcon(0xa5, 333));
    g_key_icons.push_back(KeyIcon(0xba, 334));
    g_key_icons.push_back(KeyIcon(0xbb, 335));
    g_key_icons.push_back(KeyIcon(0xbc, 336));
    g_key_icons.push_back(KeyIcon(0xbd, 337));
    g_key_icons.push_back(KeyIcon(0xbe, 338));
    g_key_icons.push_back(KeyIcon(0xbf, 339));
    g_key_icons.push_back(KeyIcon(0xc0, 340));
    g_key_icons.push_back(KeyIcon(0xdb, 341));
    g_key_icons.push_back(KeyIcon(0xdc, 342));
    g_key_icons.push_back(KeyIcon(0xdd, 343));
    g_key_icons.push_back(KeyIcon(0xde, 344));
    g_key_icons.push_back(KeyIcon(0x100, 347));
    g_key_icons.push_back(KeyIcon(0x101, 348));
    g_key_icons.push_back(KeyIcon(0x102, 349));
    g_key_icons.push_back(KeyIcon(0x103, 350));
    g_key_icons.push_back(KeyIcon(0x110, 351));
    g_key_icons.push_back(KeyIcon(0x111, 352));
    g_key_icons.push_back(KeyIcon(0x112, 353));
    g_key_icons.push_back(KeyIcon(0x113, 354));
    g_key_icons.push_back(KeyIcon(0x114, 355));
    g_key_icons.push_back(KeyIcon(0x115, 356));
    g_key_icons.push_back(KeyIcon(0x116, 357));
    g_key_icons.push_back(KeyIcon(0x117, 358));
    g_key_icons.push_back(KeyIcon(0x118, 359));
    g_key_icons.push_back(KeyIcon(0x119, 360));
    g_key_icons.push_back(KeyIcon(0x11a, 361));
    g_key_icons.push_back(KeyIcon(0x11b, 362));
    g_key_icons.push_back(KeyIcon(0x11c, 363));
    g_key_icons.push_back(KeyIcon(0x11d, 364));
    g_key_icons.push_back(KeyIcon(0x11e, 365));
    g_key_icons.push_back(KeyIcon(0x11f, 366));
    g_key_icons.push_back(KeyIcon(0x120, 367));
    g_key_icons.push_back(KeyIcon(0x121, 368));
    g_key_icons.push_back(KeyIcon(0x122, 369));
    g_key_icons.push_back(KeyIcon(0x123, 370));
    g_key_icons.push_back(KeyIcon(0x124, 371));
    g_key_icons.push_back(KeyIcon(0x125, 372));
    g_key_icons.push_back(KeyIcon(0x126, 373));
    g_key_icons.push_back(KeyIcon(0x127, 374));
    g_key_icons.push_back(KeyIcon(0x128, 375));
    g_key_icons.push_back(KeyIcon(0x129, 376));
    g_key_icons.push_back(KeyIcon(0x12a, 377));
    g_key_icons.push_back(KeyIcon(0x12b, 378));
    g_key_icons.push_back(KeyIcon(0x12c, 379));
    g_key_icons.push_back(KeyIcon(0x12d, 380));
    g_key_icons.push_back(KeyIcon(0x12e, 381));
    g_key_icons.push_back(KeyIcon(0x12f, 382));
    g_key_icons.push_back(KeyIcon(0x130, 383));
    g_key_icons.push_back(KeyIcon(0x131, 384));
    g_key_icons.push_back(KeyIcon(0x140, 385));
    g_key_icons.push_back(KeyIcon(0x141, 386));
    g_key_icons.push_back(KeyIcon(0x142, 387));
    g_key_icons.push_back(KeyIcon(0x143, 388));
    g_key_icons.push_back(KeyIcon(0x150, 389));
    g_key_icons.push_back(KeyIcon(0x151, 390));
    g_key_icons.push_back(KeyIcon(0x152, 391));
    g_key_icons.push_back(KeyIcon(0x153, 392));
    g_key_icons.push_back(KeyIcon(0x154, 393));
    g_key_icons.push_back(KeyIcon(0x155, 394));
    g_key_icons.push_back(KeyIcon(0x156, 395));
    g_key_icons.push_back(KeyIcon(0x157, 396));
    g_key_icons.push_back(KeyIcon(0x158, 397));
    g_key_icons.push_back(KeyIcon(0x159, 398));
    g_key_icons.push_back(KeyIcon(0x15a, 399));
    g_key_icons.push_back(KeyIcon(0x15b, 400));
    g_key_icons.push_back(KeyIcon(0x180, 401));
    g_key_icons.push_back(KeyIcon(0x181, 402));
    g_key_icons.push_back(KeyIcon(0x182, 403));
    g_key_icons.push_back(KeyIcon(0x183, 404));
    g_key_icons.push_back(KeyIcon(0x190, 405));
    g_key_icons.push_back(KeyIcon(0x191, 406));
    g_key_icons.push_back(KeyIcon(0x192, 407));
    g_key_icons.push_back(KeyIcon(0x193, 408));
    g_key_icons.push_back(KeyIcon(0x194, 409));
    g_key_icons.push_back(KeyIcon(0x195, 410));
    g_key_icons.push_back(KeyIcon(0x196, 411));
    g_key_icons.push_back(KeyIcon(0x197, 412));
    g_key_icons.push_back(KeyIcon(0x198, 413));
    g_key_icons.push_back(KeyIcon(0x199, 414));
    g_key_icons.push_back(KeyIcon(0x19a, 415));
    g_key_icons.push_back(KeyIcon(0x19b, 416));
    g_key_icons.push_back(KeyIcon(0x20a, 231));
    g_keyboard_icons_kind2.clear();
    g_keyboard_icons_kind2.push_back(KeyIcon(0x3, 236));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x4, 244));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x5, 290));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x6, 248));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x7, 256));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x8, 247));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x9, 255));
    g_keyboard_icons_kind2.push_back(KeyIcon(0xa, 246));
    g_keyboard_icons_kind2.push_back(KeyIcon(0xb, 256));
    g_keyboard_icons_kind2.push_back(KeyIcon(0xc, 231));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x184, 292));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x182, 256));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x183, 284));
    g_keyboard_icons_kind2.push_back(KeyIcon(0xd, 223));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x13, 225));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x18, 251));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x19, 253));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x1a, 250));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x1b, 252));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x1c, 245));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x1d, 269));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x1e, 234));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x1f, 249));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x20, 245));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x21, 236));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x22, 244));
    g_keyboard_icons_kind2.push_back(KeyIcon(0x181, 232));
    sub_1402e7350(s_device);
    g_is_ready = true;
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
        InputMgr* input = InputMgr::GetInstancePtr();
        const int type = input->GetCurrentPadType();
        const int device = sub_1402ec3b0(input->GetControlType(), type);
        if (device != s_device || kind != s_kind) {
            s_device = device;
            s_kind = kind;
            sub_1402e7350(device);
        }
        if (const KeyIcons* icons = GetActionIcons(kind, device)) {
            for (KeyIcons::const_iterator entry = icons->begin(); entry != icons->end(); ++entry) {
                if (entry->first == icon) {
                    icon = entry->second;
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
            InputMgr* input = InputMgr::GetInstancePtr();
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
                if (entry->first == icon) {
                    icon = entry->second;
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
    InputMgr* input = InputMgr::GetInstancePtr();
    InputMgr::KeyConfig scan;
    InputMgr::KeyConfig keys;
    input->ReadScanKeys(0, scan);
    input->ConvertScanToVirtual(scan.keys, keys.keys);
    return sub_1402e40e0(keys.keys[action]);
}

int sub_1402e5120(int action, int pad) {
    InputMgr* input = InputMgr::GetInstancePtr();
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

// GUESS: retail has the body of 0x1402e48b0 expanded twice in 0x1402e5280 (at
// 0x1402e5d86 and 0x1402e5f57) and calls it everywhere else. The flags it keeps
// for the result show a function that returns a string, not code by hand.
inline std::wstring MakeIcon(int icon, unsigned int size, int hspace, float scale, int kind, int device) {
    wchar_t* text = XG_NEW wchar_t[0x200];
    sub_1402e4970(icon, text, size, hspace, scale, kind, device);
    std::wstring result(text);
    delete[] text;
    return result;
}

// Puts the icons into a text. arg3 chooses between two sets of icons, arg4 and
// arg5 are the kind and the type of a pad for the mark [OK]. The result stays valid for one more call.
const wchar_t* sub_1402e5280(const wchar_t* text, int size, int arg3, int arg4, int arg5, int kind) {
    static int s_current;               // 0x141494af0
    static wchar_t s_texts[2][0x800];   // 0x141582f70
    s_current = s_current == 0 ? 1 : 0;
    std::memset(s_texts[s_current], 0, sizeof(s_texts[s_current]));
    const int type = InputMgr::GetInstancePtr()->GetControlType();
    std::wstring source(text);
    if (type == 2) {
        source = sub_1402e92f0(source, std::wstring(L"[R2] + [L2]"), std::wstring(L"[START]"));
        source = sub_1402e92f0(source, std::wstring(L"[L2] + [R2]"), std::wstring(L"[START]"));
        source = sub_1402e92f0(source, std::wstring(L"[R2]\xff0b[L2]"), std::wstring(L"[START]"));
        source = sub_1402e92f0(source, std::wstring(L"[L2]\xff0b[R2]"), std::wstring(L"[START]"));
        source = sub_1402e92f0(source, L"[BTN_4][BTN_3][BTN_4][BTN_4][BTN_4][BTN_4][BTN_4]",
                               L"[BTN_4] [BTN_3] [BTN_4] [BTN_4] [BTN_4] [BTN_4] [BTN_4]");
    }
    wchar_t line[0x800];
    std::memset(line, 0, sizeof(line));
    std::wcscpy(line, source.c_str());
    for (int i = 0; i < 32; ++i) {
        wchar_t before[0x800];
        std::memset(before, 0, sizeof(before));
        wchar_t after[0x800];
        std::memset(after, 0, sizeof(after));
        const wchar_t* mark = s_marks[i];
        const wchar_t* found = std::wcsstr(line, mark);
        while (found) {
            std::memcpy(before, line, (found - line) * sizeof(wchar_t));
            std::wcscpy(after, found + std::wcslen(mark));
            std::memset(line, 0, sizeof(line));
            std::wcscat(line, before);
            if (i == 31) {
                if (type == 2) {
                    std::wcscat(line, MakeIcon(0x1d, size, 4, 1.0f, 1, -1).c_str());
                } else {
                    std::wcscat(line, MakeIcon(0x13, size, 4, 1.0f, 1, -1).c_str());
                }
            } else if (i == 10 && type == 2) {
                std::wcscat(line, sub_1402e48b0(0xd, size, 4, 1.0f, 1, -1).c_str());
                std::wcscat(line, sub_1402e48b0(0x11, size, 4, 1.0f, 1, -1).c_str());
                std::wcscat(line, sub_1402e48b0(0xe, size, 4, 1.0f, 1, -1).c_str());
                std::wcscat(line, sub_1402e48b0(0x10, size, 4, 1.0f, 1, -1).c_str());
            } else if (i == 12) {
                std::wcscat(line, sub_1402e48b0(0xe, size, 4, 1.0f, 1, -1).c_str());
            } else if (i == 14 && type == 2) {
                std::wcscat(line, sub_1402e48b0(0xea, size, 4, 1.0f, 1, -1).c_str());
            } else if (i == 14 && (type == 0 || type == 1)) {
                std::wcscat(line, sub_1402e48b0(0x13, size, 4, 1.0f, 1, -1).c_str());
            } else if (i == 25) {
                std::wcscat(line, sub_1402e48b0(0x22, size, 4, 1.0f, 1, -1).c_str());
            } else if (!arg3) {
                if (i == 17) {
                    std::wcscat(line, sub_1402e48b0(0x1a, size, 4, 1.0f, 1, -1).c_str());
                } else if (i == 18) {
                    std::wcscat(line, sub_1402e48b0(0x1b, size, 4, 1.0f, 1, -1).c_str());
                } else if (i == 22) {
                    std::wcscat(line, sub_1402e48b0(0x1f, size, 4, 1.0f, 1, -1).c_str());
                } else if (type == 2) {
                    if (i == 5 && sub_1403c2b90()) {
                        std::wcscat(line, sub_1402e48b0(7, size, 4, 1.0f, 1, -1).c_str());
                    } else if (i == 7 && sub_1403c2b90()) {
                        std::wcscat(line, sub_1402e48b0(0xe9, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 14 && !sub_1403c2b90()) {
                        std::wcscat(line, sub_1402e48b0(0x1d, size, 4, 1.0f, 1, -1).c_str());
                    } else if (i == 16 && Lobby::CLobbyTutorial::HasInstance() &&
                               Lobby::CLobbyTutorial::GetInstance()->GetId() == 0x20d) {
                        std::wcscat(line, sub_1402e48b0(0x14b, size, 4, 1.0f, 1, -1).c_str());
                    } else if (i == 23 && Lobby::CLobbyTutorial::HasInstance() &&
                               Lobby::CLobbyTutorial::GetInstance()->GetId() == 0x20d) {
                        std::wcscat(line, sub_1402e48b0(0xf4, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 23 && sub_1403c2b90()) {
                        std::wcscat(line, sub_1402e48b0(0xf5, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 23) {
                        std::wcscat(line, sub_1402e48b0(0x1e, size, 4, 1.0f, 1, -1).c_str());
                    } else if (i == 24) {
                        std::wcscat(line, sub_1402e48b0(0xec, size, 4, 1.0f, 1, -1).c_str());
                    } else {
                        std::wcscat(line, sub_1402e48b0(i + 3, size, 4, 1.0f, 1, -1).c_str());
                    }
                } else if (type == 0 || type == 1) {
                    if (i == 16 && Lobby::CLobbyTutorial::HasInstance() &&
                        Lobby::CLobbyTutorial::GetInstance()->GetId() == 0x20d) {
                        std::wcscat(line, sub_1402e48b0(0x19, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 23) {
                        std::wcscat(line, sub_1402e48b0(0x20, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 24) {
                        std::wcscat(line, sub_1402e48b0(3, size, 4, 1.0f, 1, -1).c_str());
                    } else {
                        std::wcscat(line, sub_1402e48b0(i + 3, size, 4, 1.0f, 1, -1).c_str());
                    }
                } else {
                    std::wcscat(line, sub_1402e48b0(i + 3, size, 4, 1.0f, 0, -1).c_str());
                }
            } else {
                if (i == 11) {
                    std::wcscat(line, sub_1402e48b0(0x11, size, 4, 1.0f, 1, -1).c_str());
                } else if (i == 23) {
                    std::wcscat(line, sub_1402e4eb0(size, 4, 1.0f,
                                                    Lobby::CLobbyTutorial::HasInstance() &&
                                                        Lobby::CLobbyTutorial::GetInstance()->GetId() == 0x190).c_str());
                } else if (i == 24) {
                    const int device = sub_1402ec3b0(arg4, arg5);
                    std::wcscat(line, sub_1402e48b0(0x21, size, 4, 1.0f, 1, device).c_str());
                } else if (i == 26) {
                    std::wcscat(line, sub_1402e48b0(0x1c, size, 4, 1.0f, 1, -1).c_str());
                } else if (i == 27) {
                    std::wcscat(line, sub_1402e48b0(9, size, 4, 1.0f, 1, -1).c_str());
                } else if (i == 30) {
                    std::wcscat(line, sub_1402e48b0(0xf, size, 4, 1.0f, 1, -1).c_str());
                } else if (type == 2) {
                    if (i == 2) {
                        std::wcscat(line, sub_1402e48b0(5, size, 4, 1.0f, kind, -1).c_str());
                    } else if (i == 3) {
                        std::wcscat(line, sub_1402e48b0(6, size, 4, 1.0f, kind, -1).c_str());
                    } else if (i == 6 || i == 7) {
                        std::wcscat(line, sub_1402e48b0(0xe9, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 19) {
                        std::wcscat(line, sub_1402e48b0(0x1c, size, 4, 1.0f, 2, -1).c_str());
                    } else if (i == 28) {
                        std::wcscat(line, sub_1402e48b0(0xea, size, 4, 1.0f, 1, -1).c_str());
                    } else if (i == 29) {
                        std::wcscat(line, sub_1402e48b0(0x13, size, 4, 1.0f, 1, -1).c_str());
                    } else {
                        std::wcscat(line, sub_1402e48b0(i + 3, size, 4, 1.0f, 1, -1).c_str());
                    }
                } else {
                    std::wcscat(line, sub_1402e48b0(i + 3, size, 4, 1.0f, 1, -1).c_str());
                }
            }
            std::wcscat(line, after);
            found = std::wcsstr(line, mark);
        }
    }
    std::wcscpy(s_texts[s_current], line);
    std::wcscat(s_texts[s_current], L"\0");
    return s_texts[s_current];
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
