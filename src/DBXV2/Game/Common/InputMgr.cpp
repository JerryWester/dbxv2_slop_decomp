#include <windows.h>
#include <cstdlib>
#include <cstring>
#include "Afx/IFramework.h"
#include "Drv/Pad/Capabilities.h"
#include "XG/Heap.h"
#include "XG/Path.h"
#include "Game/Common/InputMgr.h"

namespace XG {
namespace Game {
namespace Common {

extern int g_14158514c;  // set once the key settings are written

// Not a scan code; the conversions keep it.
static const unsigned int KEY_NONE = 0x20a;

extern const InputMgr::KeyConfig s_default_scan_keys = {{
    0x11, 0x1f, 0x1e, 0x20, 0xee, 0xef, 0x10, 0x39, 0x12, 0x38, 0x2a, 0xf0,
    0x20a, 0x21, 0x13, 0x02, 0x03, 0x0f, 0x1d, 0x2c, 0x2e, 0x9d, 0x01,
}};

static const wchar_t* s_key_names[InputMgr::KEY_NUM] = {
    L"Forward", L"Backward", L"Left", L"Right", L"Weak Attack", L"Strong Attack",
    L"Ki Blast", L"Jump", L"Guard", L"Descend", L"Boost/Step", L"Lock On",
    L"Cycle Target", L"Skill Display", L"Ultimate Display", L"Scouter",
    L"Quest Info", L"Battle Item", L"Chat", L"Dragon_Radar", L"Chat_LOGGER",
    L"Photo mode", L"PAUSE",
};

InputMgr::InputMgr() : m_current_pad(-1) {
    m_player_pads[0].pad = 9;
    m_player_pads[1].pad = -1;
    std::memset(m_keys, 0, sizeof(m_keys) + sizeof(m_scan_keys));
    std::memset(m_pads, 0, sizeof(m_pads));
}

InputMgr::~InputMgr() {}

void InputMgr::ConvertScanToVirtual(const unsigned int* scan, unsigned int* out) {
    for (int i = 0; i < KEY_NUM; ++i) {
        out[i] = scan[i] != KEY_NONE ? Drv::Keybd::GetVirtualFromScan(scan[i]) : KEY_NONE;
    }
}

void InputMgr::ConvertToRemap(const PadConfig& config, Drv::Pad::Remap& remap) {
    remap.buttons[config.buttons[10]] = 0;
    remap.buttons[config.buttons[12]] = 1;
    remap.buttons[config.buttons[9]] = 2;
    remap.buttons[config.buttons[11]] = 3;
    remap.buttons[config.buttons[3]] = 0x10;
    remap.buttons[config.buttons[2]] = 0x11;
    remap.buttons[config.buttons[0]] = 0x12;
    remap.buttons[config.buttons[1]] = 0x13;
    remap.buttons[config.buttons[4]] = 0x14;
    remap.buttons[config.buttons[8]] = 0x15;
    remap.buttons[config.buttons[15]] = 0x17;
    remap.buttons[config.buttons[5]] = 0x18;
    remap.buttons[config.buttons[13]] = 0x19;
    remap.buttons[config.buttons[14]] = 0x16;
    remap.buttons[config.buttons[6]] = 0x1a;
    remap.buttons[config.buttons[7]] = 0x1b;

    for (int i = 0; i < 6; ++i) remap.axes[i].index = -1;
    unsigned int axis0 = config.axes[0].index;
    remap.axes[axis0].index = 0;
    remap.axes[axis0].center = config.axes[0].center;
    remap.axes[axis0].scale = config.axes[0].scale;
    unsigned int axis1 = config.axes[1].index;
    remap.axes[axis1].index = 1;
    remap.axes[axis1].center = config.axes[1].center;
    remap.axes[axis1].scale = config.axes[1].scale;
    unsigned int axis2 = config.axes[2].index;
    remap.axes[axis2].index = 3;
    remap.axes[axis2].center = config.axes[2].center;
    remap.axes[axis2].scale = config.axes[2].scale;
    unsigned int axis3 = config.axes[3].index;
    remap.axes[axis3].index = 4;
    remap.axes[axis3].center = config.axes[3].center;
    remap.axes[axis3].scale = config.axes[3].scale;

    // The two axes without a setting get the first free places.
    int i;
    for (i = 0; i < 6; ++i) {
        if (remap.axes[i].index == -1) {
            remap.axes[i].index = 2;
            ++i;
            break;
        }
    }
    for (; i < 6; ++i) {
        if (remap.axes[i].index == -1) {
            remap.axes[i].index = 5;
            break;
        }
    }
}

// The driver button of each physical button before the settings apply.
extern const unsigned char s_default_buttons[32] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x12, 0x10, 0x11, 0x13, 0x14, 0x15, 0x1a, 0x1b, 0x16, 0x17, 0x18, 0x19, 0x1c, 0x1d, 0x1e, 0x1f,
};

void InputMgr::RegisterRemaps(int pad1, int pad2) {
    Drv::Pad::Remap remap;
    std::memset(remap.axes, 0, sizeof(remap.axes));
    for (int i = 0; i < 6; ++i) {
        remap.axes[i].index = i;
        remap.axes[i].scale = 0x7fff;
    }
    remap.axes[1].scale = -0x7fff;
    remap.axes[5].scale = -0x7fff;
    std::memcpy(remap.buttons, s_default_buttons, sizeof(remap.buttons));
    if (GetPadKind(pad1) == 1 && Drv::Pad::GetStatus(pad1) == 1) {
        ConvertToRemap(m_pads[pad1][0], remap);
        Drv::Pad::RegisterRemap(Drv::Pad::GetCapabilities(pad1).names[1], remap);
    }
    if (GetPadKind(pad2) == 1 && Drv::Pad::GetStatus(pad2) == 1) {
        ConvertToRemap(m_pads[pad2][1], remap);
        Drv::Pad::RegisterRemap(Drv::Pad::GetCapabilities(pad2).names[1], remap);
    }
}

void InputMgr::ApplyRemap() {
    Drv::Pad::ApplyRemap();
}

int InputMgr::GetPadType(int pad) {
    return Drv::Pad::GetCapabilities(pad).type;
}

int InputMgr::GetPadKind(int pad) {
    if (pad <= 3) return 0;
    if (pad <= 7) return 1;
    return 2;
}

void InputMgr::GetDefaultKeys(KeyConfig& out) {
    GetDefaultScanKeys(out);
    ConvertScanToVirtual(out.keys, out.keys);
}

void InputMgr::GetDefaultScanKeys(KeyConfig& out) {
    out = s_default_scan_keys;
}

void InputMgr::GetDefaultPadConfig(PadConfig& out, int pad) {
    out.is_default = 1;
    if (Drv::Pad::GetCapabilities(pad).names[0] == nullptr) return;
    if (pad >= 4 && pad <= 7) {
        Drv::Pad::Remap remap;
        if (Drv::Pad::GetDefaultRemap(Drv::Pad::GetCapabilities(pad).names[0], remap) == 0) {
            ConvertFromRemap(remap, out);
            return;
        }
    }
    GetDefaultPadConfig(out);
}

void InputMgr::GetDefaultPadConfig(PadConfig& out) {
    out.is_default = 1;
    const char* name = Drv::Pad::GetCapabilities(0).names[0];
    if (name == nullptr) return;
    Drv::Pad::Remap remap;
    Drv::Pad::GetDefaultRemap(name, remap);
    ConvertFromRemap(remap, out);
}

InputMgr::KeyConfig& InputMgr::GetKeys(int player) {
    return m_keys[player];
}

InputMgr::KeyConfig& InputMgr::GetScanKeys(int player) {
    return m_scan_keys[player];
}

int InputMgr::GetCurrentPadType() {
    return Drv::Pad::GetCapabilities(m_current_pad).type;
}

const char* const* InputMgr::GetPadNames(int index) {
    return Drv::Pad::GetCapabilities(index + 4).names;
}

InputMgr::PadConfig& InputMgr::GetPadConfig(int player, int pad) {
    return m_pads[pad >= 4 ? pad : 0][player];
}

int InputMgr::GetPadNum() {
    return Drv::GetDeviceNum(Drv::MODULE_PAD) - 4;
}

int InputMgr::IsCurrentKind1() {
    return GetPadKind(m_current_pad) == 1;
}

int InputMgr::IsCurrentType4or5() {
    int type = GetCurrentPadType();
    return type == 4 || type == 5;
}

int InputMgr::IsCurrentKind2() {
    return GetPadKind(m_current_pad) == 2;
}

int InputMgr::IsCurrentKind0() {
    return GetPadKind(m_current_pad) == 0;
}

int InputMgr::LoadKeys(int player, KeyConfig& scan, bool apply) {
    wchar_t path[MAX_PATH];
    Afx::IFramework::GetInstance()->vf46(path);
    AppendPathW(path, L"key_config.ini");
    wchar_t section[32];
    wsprintfW(section, L"PLAYER %d - KEYBOARD", player);
    // The pause key is neither read nor written.
    for (int i = 0; i < KEY_PAUSE; ++i) {
        wchar_t value[16];
        if (GetPrivateProfileStringW(section, s_key_names[i], nullptr, value, 16, path) == 0) return 0;
        scan.keys[i] = _wtoi(value);
    }
    if (apply) {
        KeyConfig* keys = &m_keys[player];
        ConvertScanToVirtual(scan.keys, keys->keys);
    }
    return 1;
}

static inline int FindButton(const Drv::Pad::Remap& remap, int button) {
    for (int i = 0; i < 32; ++i) {
        if (remap.buttons[i] == button) return i;
    }
    return -1;
}

static inline int FindAxis(const Drv::Pad::Remap& remap, int axis) {
    for (int i = 0; i < 6; ++i) {
        if (remap.axes[i].index == axis) return i;
    }
    return -1;
}

void InputMgr::ConvertFromRemap(const Drv::Pad::Remap& remap, PadConfig& out) {
    out.buttons[10] = FindButton(remap, 0);
    out.buttons[12] = FindButton(remap, 1);
    out.buttons[9] = FindButton(remap, 2);
    out.buttons[11] = FindButton(remap, 3);
    out.buttons[3] = FindButton(remap, 0x10);
    out.buttons[2] = FindButton(remap, 0x11);
    out.buttons[0] = FindButton(remap, 0x12);
    out.buttons[1] = FindButton(remap, 0x13);
    out.buttons[4] = FindButton(remap, 0x14);
    out.buttons[8] = FindButton(remap, 0x15);
    out.buttons[5] = FindButton(remap, 0x18);
    out.buttons[13] = FindButton(remap, 0x19);
    out.buttons[14] = FindButton(remap, 0x16);
    out.buttons[15] = FindButton(remap, 0x17);
    out.buttons[6] = FindButton(remap, 0x1a);
    out.buttons[7] = FindButton(remap, 0x1b);
    out.axes[0].index = FindAxis(remap, 0);
    out.axes[0].center = remap.axes[out.axes[0].index].center;
    out.axes[0].scale = remap.axes[out.axes[0].index].scale;
    out.axes[1].index = FindAxis(remap, 1);
    out.axes[1].center = remap.axes[out.axes[1].index].center;
    out.axes[1].scale = remap.axes[out.axes[1].index].scale;
    out.axes[2].index = FindAxis(remap, 3);
    out.axes[2].center = remap.axes[out.axes[2].index].center;
    out.axes[2].scale = remap.axes[out.axes[2].index].scale;
    out.axes[3].index = FindAxis(remap, 4);
    out.axes[3].center = remap.axes[out.axes[3].index].center;
    out.axes[3].scale = remap.axes[out.axes[3].index].scale;
}

void InputMgr::SaveKeys(int player, const KeyConfig& scan) {
    wchar_t path[MAX_PATH];
    Afx::IFramework::GetInstance()->vf46(path);
    AppendPathW(path, L"key_config.ini");
    wchar_t section[64];
    wsprintfW(section, L"PLAYER %d - KEYBOARD", player);
    for (int i = 0; i < KEY_NUM; ++i) {
        wchar_t value[16];
        wsprintfW(value, L"%d", scan.keys[i]);
        if (std::wcscmp(L"PAUSE", s_key_names[i]) != 0) {
            WritePrivateProfileStringW(section, s_key_names[i], value, path);
        }
    }
    g_14158514c = 1;
}

void InputMgr::SetKeys(int player, const KeyConfig& keys, bool without_saving) {
    m_keys[player] = keys;
    for (int i = 0; i < KEY_NUM; ++i) {
        unsigned int key = m_keys[player].keys[i];
        m_scan_keys[player].keys[i] = key != KEY_NONE ? Drv::Keybd::GetScanFromVirtual(key) : KEY_NONE;
    }
    if (!without_saving) SaveKeys(player, m_scan_keys[player]);
}

void InputMgr::SetCurrentPad(int pad) {
    if (m_current_pad != pad) {
        m_current_pad = pad;
        m_is_changed = 1;
    }
}

void InputMgr::SetPlayerPad(int player, int pad) {
    m_player_pads[player].pad = pad;
    m_player_pads[player].product = Drv::Pad::GetCapabilities(pad).product;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
