#include "Game/Menu/OptionKeyConfig.h"
#include <algorithm>
#include <cstdlib>
#include <cwchar>
#include <iomanip>
#include <sstream>
#include "Drv/Drv.h"
#include "Drv/Pad/PadModule.h"
#include "Game/Common/KeyboardSystem.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/MenuOptionHud.h"

namespace std {
extern template basic_string<wchar_t>::basic_string(const basic_string<wchar_t>&);  // 0x1401cbb80
extern template void _Destroy_range<allocator<XG::Game::Menu::OptionKeyDevice>>(
    XG::Game::Menu::OptionKeyDevice*, XG::Game::Menu::OptionKeyDevice*,
    allocator<XG::Game::Menu::OptionKeyDevice>&);  // 0x14069fa20
}

// Two flags, both 1 before the call; see InputMgr.cpp.
struct SystemFlags1402f5030 {
    SystemFlags1402f5030() : unk00(1), unk04(1) {}

    int unk00;
    int unk04;
};
void sub_1402f5030(SystemFlags1402f5030* out);

namespace XG {
namespace Game {
namespace Common {
extern InputMgr* g_141568158;
namespace Pad {
void SetUnk141585128(bool value);                             // 0x1402ee140
int FindMovedAxis(const std::vector<int>& pads, int* value);  // 0x1402eeac0, -1: none
int FindPressedButton(const std::vector<int>& pads);          // 0x1402eecc0, -1: none
const Drv::DeviceStatus kConnected = static_cast<Drv::DeviceStatus>(1);
}
}  // namespace Common
namespace Menu {
const wchar_t* sub_14066d170(OggyBase* self, const wchar_t* key, int first, int second);
int sub_14066d5b0(OggyBase* self);  // whether the second button closed the dialog

// The numbers that the movie gives the actions, plus 1, in the order of the
// actions: of the keyboard and of the pads.
std::size_t g_keyNumbers1414c0c60[22] = {18, 19, 20, 21, 1, 2, 3, 4, 7, 5, 6, 8, 9, 11, 12, 13, 14, 15, 16, 10, 17, 22};
std::size_t g_padNumbers1414c0d10[24] = {1,  2,  3,  4,  7,  5,  6,  10, 8,  11, 12, 13,
                                         14, 9,  15, 16, 17, 18, 19, 20, 21, 22, 23, 24};

enum { kKeyInputNum = 22, kPadInputNum = 24, kWheel = 0x20a, kAxisInput = 0x7fbc, kAxisEnd = 0x7fff };

// What InputMgr::GetPadNames returns, the names of Drv::Pad::Capabilities.
struct PadNames {
    const char* names[2];
    wchar_t product_name[260];
    GUID product;
};
static_assert(offsetof(PadNames, product) == 0x218, "copied to OptionKeyDevice::product60");

static inline std::size_t GetNumber(std::size_t entry, int kind) {
    return kind != OptionKeyDevice::KIND_KEYBOARD ? g_padNumbers1414c0d10[entry] : g_keyNumbers1414c0c60[entry];
}

static inline void SetNumber(Common::OggyUiNumberPrefix& value, double number) {
    value.type = 4;
    value.number = number;
}

// The place of a number among the actions, plus 1.
static __forceinline std::size_t FindPlace(std::size_t key, int kind) {
    if (kind != OptionKeyDevice::KIND_KEYBOARD) {
        for (std::size_t i = 0; i < 24; ++i) {
            if (g_padNumbers1414c0d10[i] == key) return i + 1;
        }
    } else {
        for (std::size_t i = 0; i < 22; ++i) {
            if (g_keyNumbers1414c0c60[i] == key) return i + 1;
        }
    }
    return key;
}

inline void OptionKeyConfig::DeleteDialog() {
    if (m_owner40->m_obj728 != nullptr) {
        delete m_owner40->m_obj728;
        m_owner40->m_obj728 = nullptr;
    }
}

inline void OptionKeyConfig::SetKeyBindingMode(double mode) {
    Common::OggyUiNumberPrefix value;
    value.type = 4;
    value.number = mode;
    m_ui38->interface->set_member(m_ui38, m_setKeyBindingMode28, nullptr, 1,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(&value));
}

inline void OptionKeyConfig::ForceQuit() {
    m_ui38->interface->set_member(m_ui38, m_forceQuit30, nullptr, 0, nullptr);
}

__forceinline void OptionKeyConfig::OpenDialog(int mode, const wchar_t* key) {
    m_owner40->m_obj728 = XG_NEW CmnDialog();
    m_owner40->m_obj728->Open(mode, m_owner40->GetText(key), 0, nullptr, nullptr, 0, -1, -1);
}

void OptionKeyConfig::SetInput() {
    OptionKeyEntry& entry = m_devices70[m_device48].players30[m_player54][m_entry58];
    entry.value00 = m_input5c;
    SetupMappingEntry(m_device48 * 2 + m_player54,
                      static_cast<int>(GetNumber(m_entry58, m_devices70[m_device48].kind00)) - 1, entry.text0c,
                      entry.value00, m_devices70[m_device48].text_kind28);
    if (entry.type10 == OptionKeyEntry::TYPE_AXIS) {
        OptionKeyEntry* const entries = m_devices70[m_device48].players30[m_player54].data();
        const std::size_t other = entries[m_entry58].shared18;
        entries[other].value00 = -m_input5c;
        SetupMappingEntry(m_device48 * 2 + m_player54, static_cast<int>(other), entries[other].text0c,
                          entries[other].value00, m_devices70[m_device48].text_kind28);
    }
}

inline void OptionKeyConfig::RegisterPlayers() {
    for (int i = 0; i < 2; ++i) {
        Common::OggyUiNumberPrefix arguments[2];
        SetNumber(arguments[0], i);
        const wchar_t* text = sub_14066d170(m_owner40, m_owner40->MakeTextKey(0, 0, i), 0, 0);
        arguments[1].type = 6;
        arguments[1].wide_string = text;
        arguments[1].length = static_cast<int>(std::wcslen(text));
        m_ui38->interface->set_member(m_ui38, m_registPlayerData18, nullptr, 2,
                                      reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
    }
}

inline void OptionKeyConfig::RegisterController(int kind, int type, std::size_t entry_num) {
    Common::OggyUiNumberPrefix arguments[3];
    SetNumber(arguments[0], kind);
    SetNumber(arguments[1], type);
    SetNumber(arguments[2], static_cast<double>(entry_num));
    m_ui38->interface->set_member(m_ui38, m_registerController20, nullptr, 3,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
}

inline void OptionKeyConfig::AddDeviceNames(const std::vector<std::wstring>& names, int num) {
    for (int i = 0; i < num; ++i) {
        Common::OggyUiNumberPrefix arguments[2];
        SetNumber(arguments[0], 0.0);
        arguments[1].type = 6;
        const std::wstring& name = names[i];
        arguments[1].wide_string = name.c_str();
        arguments[1].length = static_cast<int>(name.size());
        m_ui38->interface->set_member(m_ui38, m_addSpinText10, nullptr, 2,
                                      reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
    }
}

bool OptionKeyConfig::HasAllKeys() const {
    for (const OptionKeyDevice& device : m_devices70) {
        for (unsigned int i = 0; i < 2; ++i) {
            for (const OptionKeyEntry& entry : device.players30[i]) {
                if (entry.value00 == -1) return false;
            }
        }
    }
    return true;
}

void OptionKeyConfig::Load() {
    SystemFlags1402f5030 flags;
    sub_1402f5030(&flags);
    m_isDefault00 = flags.unk00 != 0;
    m_devices70.clear();
    AddKeyboard();
    AddXInput();
    AddPads();
}

bool OptionKeyConfig::FindPadInput() {
    Drv::Pad::GetRawInput(4);
    if (m_devices70.size() <= m_device48) return false;
    int value = 1;
    std::vector<int> pads;
    pads.clear();
    const GUID product = m_devices70[m_device48].product60;
    const unsigned int num = Drv::GetDeviceNum(Drv::MODULE_PAD);
    for (unsigned int i = 4; i < num; ++i) {
        if (Drv::Pad::GetStatus(i) == Common::Pad::kConnected && Drv::Pad::GetCapabilities(i).product == product) {
            pads.push_back(i);
        }
    }
    switch (m_devices70[m_device48].players30[m_player54][m_entry58].type10) {
    case OptionKeyEntry::TYPE_BUTTON: {
        const int button = Common::Pad::FindPressedButton(pads);
        if (button > -1) {
            m_input5c = button;
            return true;
        }
        break;
    }
    case OptionKeyEntry::TYPE_AXIS: {
        unsigned int axis = Common::Pad::FindMovedAxis(pads, &value);
        if (axis <= 5) {
            if (m_number50 == 4 || m_number50 == 5) {
                switch (static_cast<int>(axis)) {
                case 3:
                    axis = 2;
                    break;
                case 4:
                    axis = 5;
                    break;
                }
            }
            if (value > 0) {
                m_input5c = value - axis;
            } else {
                m_input5c = axis + value;
            }
            return true;
        }
        break;
    }
    }
    return false;
}

bool OptionKeyConfig::FindXInput() {
    if (m_devices70.size() <= m_device48) return false;
    int value = 1;
    std::vector<int> pads;
    pads.clear();
    for (unsigned int i = 0; i < 4; ++i) {
        if (Drv::Pad::GetStatus(i) == Common::Pad::kConnected) pads.push_back(i);
    }
    switch (m_devices70[m_device48].players30[m_player54][m_entry58].type10) {
    case OptionKeyEntry::TYPE_BUTTON: {
        const int button = Common::Pad::FindPressedButton(pads);
        if (button > -1) {
            m_input5c = button;
            return true;
        }
        break;
    }
    case OptionKeyEntry::TYPE_AXIS: {
        const unsigned int axis = Common::Pad::FindMovedAxis(pads, &value);
        if (axis <= 5) {
            if (value > 0) {
                m_input5c = value - axis;
            } else {
                m_input5c = axis + value;
            }
            return true;
        }
        break;
    }
    }
    return false;
}

void OptionKeyConfig::MakePadConfig(const std::vector<OptionKeyEntry>& entries, Common::InputMgr::PadConfig* out) {
    for (std::size_t i = 0, number = 0; i < entries.size(); ++i) {
        if (i > Common::InputMgr::PAD_BUTTON_NUM - 1) {
            // Each axis has two actions; the first one holds it.
            if (i % 2 == 0) {
                const int axis = static_cast<int>(number) / 2 * 3;
                const int value = entries[i].value00;
                if (std::abs(value) > kAxisInput) {
                    (&out->axes[0].index)[axis] = kAxisEnd - std::abs(value);
                    (&out->axes[0].index)[axis + 2] = value < 0 ? -kAxisEnd : kAxisEnd;
                }
            }
            ++number;
        } else {
            out->buttons[i] = entries[i].value00;
        }
    }
}

bool OptionKeyConfig::EndInput() {
    if (Drv::Pad::GetInput(0).buttons != 0) return false;
    SetKeyBindingMode(0.0);
    Common::Pad::SetUnk141585128(false);
    g_option_sys_8150->m_unk10 = 1;
    DeleteDialog();
    m_update88 = &OptionKeyConfig::UpdateNone;
    return true;
}

int OptionHudSub458::GetDeviceNum() const { return static_cast<int>(m_config->m_devices70.size()); }

std::wstring OptionHudSub458::GetText() const { return m_config->m_text98; }

bool OptionHudSub458::Initialize(Common::OggyUiPrefix* ui) {
    m_config->m_ui38 = ui;
    m_config->m_setupMappingEntry08 = m_config->m_ui38->interface->lookup(m_config->m_ui38, "qlocSetupMappingEntryForDevice");
    m_config->m_addSpinText10 = m_config->m_ui38->interface->lookup(m_config->m_ui38, "AddSpinText");
    m_config->m_registPlayerData18 = m_config->m_ui38->interface->lookup(m_config->m_ui38, "RegistPlayerData");
    m_config->m_registerController20 = m_config->m_ui38->interface->lookup(m_config->m_ui38, "qlocRegisterController");
    m_config->m_setKeyBindingMode28 = m_config->m_ui38->interface->lookup(m_config->m_ui38, "SetKeyBindingMode");
    m_config->m_forceQuit30 = m_config->m_ui38->interface->lookup(m_config->m_ui38, "QlocForceQuit");
    m_config->Load();
    m_config->Show(0, 0);
    return true;
}

void OptionHudSub458::Reset() { m_config->Load(); }

void OptionHudSub458::Quit() {
    OptionKeyConfig* config = m_config;
    if (config->m_owner40->m_obj728 != nullptr) return;
    for (OptionKeyDevice& device : config->m_devices70) {
        for (unsigned int player = 0; player < 2; ++player) {
            int number = 0;
            for (const OptionKeyEntry& entry : device.players30[player]) {
                if (entry.value00 != entry.saved04) device.changed80.push_back(number);
                ++number;
            }
            if (device.changed80.size() != 0) {
                config->OpenDialog(2, L"QLOC_INPUT_SAVE_CONFIRM");
                config->m_update88 = &OptionKeyConfig::UpdateSave;
                return;
            }
        }
    }
    if (!config->HasAllKeys()) config->AskWithoutAllKeys();
    config->m_update88 = &OptionKeyConfig::UpdateQuit;
}

void OptionKeyConfig::Save() {
    for (std::size_t i = 0; i < m_devices70.size(); ++i) {
        for (unsigned int player = 0; player < 2; ++player) {
            const std::vector<OptionKeyEntry>& entries = m_devices70[i].players30[player];
            switch (m_devices70[i].kind00) {
            case OptionKeyDevice::KIND_KEYBOARD: {
                Common::InputMgr::KeyConfig keys;
                for (std::size_t key = 0; key < entries.size(); ++key) keys.keys[key] = entries[key].value00;
                Common::g_141568158->SetKeys(player, keys, false);
                break;
            }
            case OptionKeyDevice::KIND_XINPUT: {
                Common::InputMgr::PadConfig config;
                MakePadConfig(entries, &config);
                config.is_default = m_isDefault00 != 0;
                Common::g_141568158->SetXInputConfig(player, config, false);
                break;
            }
            case OptionKeyDevice::KIND_PAD: {
                Common::InputMgr::PadConfig config;
                MakePadConfig(entries, &config);
                config.is_default = m_isDefault00 != 0;
                Common::g_141568158->SetPadConfig(player, m_devices70[i].pad78, config, false);
                break;
            }
            }
        }
    }
}

void OptionHudSub458::SetDefault(bool is_default) {
    m_config->Load();
    m_config->m_isDefault00 = is_default;
    m_config->Save();
}

void OptionHudSub458::Show(int device, int place) { m_config->Show(device, place); }

// The input of an action: a button, or the end of an axis with the direction as
// its sign. The directions are converted one after the other.
static inline int GetPadValue(OptionHudSub740& converter, const Common::InputMgr::PadConfig& config, int number) {
    if (number > Common::InputMgr::PAD_BUTTON_NUM - 1) {
        const int axis = converter.m_direction108 / 2 * 3;
        const int index = (&config.axes[0].index)[axis];
        const int scale = (&config.axes[0].index)[axis + 2];
        const int value = scale > 0 ? scale - index : index + scale;
        const int result = number % 2 != 0 ? -value : value;
        ++converter.m_direction108;
        if (converter.m_input_num00 - Common::InputMgr::PAD_BUTTON_NUM == converter.m_direction108) converter.m_direction108 = 0;
        return result;
    }
    return config.buttons[number];
}

static inline std::wstring GetPadName(const OptionKeyConfig* config, int type, const wchar_t* product) {
    if (type == 4) return sub_14066d170(config->m_owner40, L"QLOC_OPT_CMN_30_002", 0, 0);
    if (type == 5) return sub_14066d170(config->m_owner40, L"QLOC_OPT_CMN_30_003", 0, 0);
    return product;
}

void OptionKeyConfig::AddPads() {
    const int num = Common::g_141568158->GetPadNum();
    m_owner40->m_sub740.m_input_num00 = kPadInputNum;
    for (unsigned int n = 0; n < num; ++n) {
        const int pad = n + 4;
        OptionKeyDevice device;
        const PadNames* names = reinterpret_cast<const PadNames*>(Common::g_141568158->GetPadNames(pad - 4));
        const Drv::Pad::Capabilities& capabilities = Drv::Pad::GetCapabilities(pad);
        Common::InputMgr::PadConfig defaults;
        Common::g_141568158->GetDefaultPadConfig(defaults, pad);
        device.name08 = GetPadName(this, capabilities.type, names->product_name);
        device.kind00 = OptionKeyDevice::KIND_PAD;
        device.type04 = capabilities.type;
        device.text_kind28 = 12;
        device.product60 = names->product;
        device.entry_num70 = kPadInputNum;
        device.pad78 = pad;
        for (unsigned int player = 0; player < 2; ++player) {
            const Common::InputMgr::PadConfig config = Common::g_141568158->GetSavedPadConfig(player, device.pad78);
            for (std::size_t i = 0; i < kPadInputNum; ++i) {
                OptionKeyEntry entry;
                const int value = GetPadValue(m_owner40->m_sub740, config, static_cast<int>(i));
                entry.value00 = value;
                entry.saved04 = value;
                entry.text0c = static_cast<int>(i);
                entry.shared18 = 0;
                entry.type10 = i > Common::InputMgr::PAD_BUTTON_NUM - 1 ? OptionKeyEntry::TYPE_AXIS : OptionKeyEntry::TYPE_BUTTON;
                if (i > Common::InputMgr::PAD_BUTTON_NUM - 1) {
                    entry.shared18 = device.players30[player][i - 1].shared18 == i ? i - 1 : i + 1;
                }
                entry.is_fixed28 = false;
                entry.number20 = i;
                device.players30[player].push_back(entry);
            }
            for (std::size_t i = 0; i < kPadInputNum; ++i) {
                device.players30[player][i].default08 = GetPadValue(m_owner40->m_sub740, defaults, static_cast<int>(i));
            }
        }
        m_devices70.push_back(device);
    }
}

// SetupMappingEntry as the game expands it in Register.
__forceinline void OptionKeyConfig::ShowMappingEntry(int setting, int number, int text, int value, int text_kind) {
    Common::OggyUiNumberPrefix arguments[4];
    SetNumber(arguments[0], setting);
    SetNumber(arguments[1], number);
    const wchar_t* key = m_owner40->MakeTextKey(0, text_kind, text);
    arguments[2].type = 6;
    arguments[2].wide_string = sub_14066d170(m_owner40, key, 0, 0);
    arguments[2].length = static_cast<int>(std::wcslen(sub_14066d170(m_owner40, key, 0, 0)));
    SetNumber(arguments[3], value);
    m_ui38->interface->set_member(m_ui38, m_setupMappingEntry08, nullptr, 4,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
}

void OptionHudSub458::Register() {
    m_config->m_owner40->RegistButton(0, 0, 0, 0, 0, 1, L"", -1);
    std::vector<std::wstring> names;
    for (std::size_t i = 0; i < m_config->m_devices70.size(); ++i) {
        names.push_back(m_config->m_devices70[i].name08);
        const OptionKeyDevice& device = m_config->m_devices70[i];
        m_config->RegisterController(device.kind00, device.type04, device.entry_num70);
        for (unsigned int player = 0; player < 2; ++player) {
            const std::vector<OptionKeyEntry>& entries = m_config->m_devices70[i].players30[player];
            for (std::size_t entry = 0; entry < entries.size(); ++entry) {
                m_config->ShowMappingEntry(static_cast<int>(player + i * 2),
                                            static_cast<int>(GetNumber(entry, m_config->m_devices70[i].kind00)) - 1,
                                            entries[entry].text0c, entries[entry].value00,
                                            m_config->m_devices70[i].text_kind28);
            }
        }
    }
    m_config->RegisterPlayers();
    m_config->AddDeviceNames(names, static_cast<int>(names.size()));
}

inline void OptionKeyConfig::SetText(int device, int place, std::wstring text) {
    m_textDevice90 = device;
    m_textPlace94 = place;
    m_text98 = text;
}

void OptionKeyConfig::Show(int device, int place) {
    if (device >= m_devices70.size()) return;
    const int entry = static_cast<int>(FindPlace(place, m_devices70[device].kind00));
    std::wstringstream key;
    if (entry == 0) {
        key << L"QLOC_OPT_TXT_00_000";
    } else {
        const std::size_t number = m_devices70[device].players30[0][entry - 1].number20;
        switch (m_devices70[device].kind00) {
        case OptionKeyDevice::KIND_KEYBOARD:
            key << L"QLOC_KEY_ACTION_GUIDE_" << std::setfill(L'0') << std::setw(2) << number;
            break;
        case OptionKeyDevice::KIND_XINPUT:
        case OptionKeyDevice::KIND_PAD:
            key << L"QLOC_PAD_ACTION_GUIDE_" << std::setfill(L'0') << std::setw(2) << number;
            break;
        default:
            key << L"Error";
            break;
        }
    }
    SetText(device, entry, m_owner40->GetText(key.str().c_str()));
}

void OptionKeyConfig::AddKeyboard() {
    OptionKeyDevice device;
    device.name08 = m_owner40->GetText(L"QLOC_OPT_CMN_30_001");
    device.text_kind28 = 11;
    device.kind00 = OptionKeyDevice::KIND_KEYBOARD;
    device.type04 = 0;
    device.entry_num70 = kKeyInputNum;
    device.pad78 = 0;
    m_devices70.push_back(device);
    for (unsigned int player = 0; player < 2; ++player) {
        Common::InputMgr::KeyConfig scan;
        Common::g_141568158->ReadScanKeys(player, scan);
        Common::InputMgr::KeyConfig keys;
        Common::g_141568158->ConvertScanToVirtual(scan.keys, keys.keys);
        Common::InputMgr::KeyConfig defaults;
        Common::g_141568158->GetDefaultKeys(defaults);
        for (std::size_t i = 0; i < kKeyInputNum; ++i) {
            OptionKeyEntry entry;
            entry.value00 = keys.keys[i];
            entry.saved04 = keys.keys[i];
            entry.shared18 = 0;
            entry.text0c = static_cast<int>(i);
            entry.default08 = defaults.keys[i];
            entry.type10 = OptionKeyEntry::TYPE_BUTTON;
            entry.is_fixed28 = false;
            entry.number20 = i;
            m_devices70[0].players30[player].push_back(entry);
        }
    }
}

void OptionKeyConfig::SetupMappingEntry(int setting, int number, int text, int value, int text_kind) {
    Common::OggyUiNumberPrefix arguments[4];
    SetNumber(arguments[0], setting);
    SetNumber(arguments[1], number);
    const wchar_t* key = m_owner40->MakeTextKey(0, text_kind, text);
    arguments[2].type = 6;
    arguments[2].wide_string = sub_14066d170(m_owner40, key, 0, 0);
    arguments[2].length = static_cast<int>(std::wcslen(sub_14066d170(m_owner40, key, 0, 0)));
    SetNumber(arguments[3], value);
    m_ui38->interface->set_member(m_ui38, m_setupMappingEntry08, nullptr, 4,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
}

void OptionKeyConfig::AddXInput() {
    std::size_t num = 0;
    for (unsigned int i = 0; i < 4; ++i) {
        if (Drv::Pad::GetStatus(i) == Common::Pad::kConnected) ++num;
    }
    if (num == 0) return;
    OptionKeyDevice device;
    device.name08 = m_owner40->GetText(L"QLOC_OPT_CMN_30_000");
    device.text_kind28 = 12;
    device.kind00 = OptionKeyDevice::KIND_XINPUT;
    device.type04 = 0;
    device.entry_num70 = kPadInputNum;
    device.pad78 = 0;
    Common::InputMgr::PadConfig defaults;
    Common::g_141568158->GetDefaultPadConfig(defaults);
    for (unsigned int player = 0; player < 2; ++player) {
        const Common::InputMgr::PadConfig config = Common::g_141568158->GetSavedPadConfig(player, device.pad78);
        for (std::size_t i = 0; i < kPadInputNum; ++i) {
            OptionKeyEntry entry;
            entry.text0c = static_cast<int>(i);
            entry.shared18 = 0;
            const int value = GetPadValue(m_owner40->m_sub740, config, static_cast<int>(i));
            entry.value00 = value;
            entry.saved04 = value;
            entry.type10 = i > Common::InputMgr::PAD_BUTTON_NUM - 1 ? OptionKeyEntry::TYPE_AXIS : OptionKeyEntry::TYPE_BUTTON;
            if (i > Common::InputMgr::PAD_BUTTON_NUM - 1) {
                entry.shared18 = device.players30[player][i - 1].shared18 == i ? i - 1 : i + 1;
            }
            entry.is_fixed28 = false;
            entry.number20 = i;
            device.players30[player].push_back(entry);
        }
        m_owner40->m_sub740.m_direction108 = 0;
        for (std::size_t i = 0; i < kPadInputNum; ++i) {
            device.players30[player][i].default08 = GetPadValue(m_owner40->m_sub740, defaults, static_cast<int>(i));
        }
        m_owner40->m_sub740.m_direction108 = 0;
    }
    m_devices70.push_back(device);
}

void OptionKeyConfig::AskWithoutAllKeys() {
    OpenDialog(1, L"QLOC_NOT_ALL_MAPPED_CONTROLLER");
    m_update88 = &OptionKeyConfig::UpdateWithoutAllKeys;
}

void OptionHudSub458::AskInput(int device, int player, int kind, int number, int entry) {
    const int place = static_cast<int>(FindPlace(entry + 1, kind));
    const int index = place - 1;
    if (m_config->m_owner40->m_obj728 != nullptr) return;
    m_config->m_device48 = device;
    m_config->m_player54 = player;
    m_config->m_kind4c = kind;
    m_config->m_number50 = number;
    m_config->m_entry58 = index;
    m_config->m_input5c = -1;
    if (m_config->m_devices70[device].players30[player][place - 1].is_fixed28) {
        m_config->m_update88 = &OptionKeyConfig::UpdateFixed;
        return;
    }
    m_config->m_owner40->m_obj728 = XG_NEW CmnDialog();
    m_config->m_owner40->m_obj728->Open(3, m_config->m_owner40->GetText(L"QLOC_PRESS_KEY"), 0, nullptr, nullptr, 0, -1, -1);
    Common::Pad::SetUnk141585128(true);
    g_option_sys_8150->m_unk10 = 0;
    m_config->m_update88 = &OptionKeyConfig::UpdateInput;
}

void OptionHudSub458::AskDefault(int device, int player, int third, int fourth) {
    if (m_config->m_owner40->m_obj728 != nullptr) return;
    m_config->m_checks60[0] = device;
    m_config->m_checks60[3] = player;
    m_config->m_checks60[1] = third;
    m_config->m_checks60[2] = fourth;
    m_config->m_owner40->m_obj728 = XG_NEW CmnDialog();
    m_config->m_owner40->m_obj728->Open(2, m_config->m_owner40->GetText(L"QLOC_DEFAULT_CONFIRMATION_CONTROLLER"), 0, nullptr, nullptr, 0, -1, -1);
    m_config->m_update88 = &OptionKeyConfig::UpdateDefault;
}

void OptionHudSub458::Update() { (m_config->*m_config->m_update88)(); }

void OptionKeyConfig::UpdateFixed() {
    SetKeyBindingMode(0.0);
    m_update88 = &OptionKeyConfig::UpdateNone;
}

void OptionKeyConfig::UpdateQuit() {
    ForceQuit();
    Common::g_141568158->ApplyPlayerSettings();
    Common::g_141568158->ApplyDefaultSettings();
    m_update88 = &OptionKeyConfig::UpdateNone;
}

void OptionKeyConfig::UpdateWithoutAllKeys() {
    if (!m_owner40->m_obj728->IsSuspended()) return;
    DeleteDialog();
    m_update88 = &OptionKeyConfig::UpdateNone;
}

void OptionKeyConfig::UpdateReassign() {
    if (!m_owner40->m_obj728->IsSuspended()) return;
    if (m_owner40->m_obj728->GetMenuFlag2()) {
        ClearSame(true);
        SetInput();
    }
    DeleteDialog();
    m_update88 = &OptionKeyConfig::UpdateNone;
}

// Not for Escape, the two Windows keys and End.
inline bool OptionKeyConfig::FindKey() {
    bool is_found;  // not set for a key that has no scan code; the game leaves it so
    const int key = Common::Keyboard::GetPressedKey();
    if (key == kWheel) {
        m_input5c = key;
        is_found = true;
    } else {
        const int ignored[] = {0x01, 0xdb, 0xdc, 0xcf};
        const int* found = std::find(std::begin(ignored), std::end(ignored), key);
        if (key > -1 && found == std::end(ignored)) {
            const unsigned int virtual_key = Drv::Keybd::GetVirtualFromScan(key);
            const unsigned int scan = Drv::Keybd::GetScanFromVirtual(virtual_key);
            if (virtual_key != 0 && scan != 0) {
                m_input5c = virtual_key;
                is_found = true;
            }
        } else {
            is_found = false;
        }
    }
    return is_found;
}

void OptionKeyConfig::UpdateInput() {
    if (!m_owner40->m_obj728->vf07()) return;
    if (m_owner40->m_obj728->IsSuspended()) {
        EndInput();
        return;
    }
    bool is_found;
    switch (m_kind4c) {
    case OptionKeyDevice::KIND_KEYBOARD:
        is_found = FindKey();
        break;
    case OptionKeyDevice::KIND_XINPUT:
        is_found = FindXInput();
        break;
    case OptionKeyDevice::KIND_PAD:
        is_found = FindPadInput();
        break;
    default:
        return;
    }
    if (is_found) m_update88 = &OptionKeyConfig::UpdateInputEnd;
}

void OptionKeyConfig::UpdateDefault() {
    if (!m_owner40->m_obj728->vf07()) return;
    if (!m_owner40->m_obj728->IsSuspended()) return;
    if (m_owner40->m_obj728->GetMenuFlag2()) {
        for (OptionKeyEntry& entry : m_devices70[m_checks60[0]].players30[m_checks60[3]]) entry.value00 = entry.default08;
        const std::vector<OptionKeyEntry>& entries = m_devices70[m_checks60[0]].players30[m_checks60[3]];
        for (std::size_t i = 0; i < entries.size(); ++i) {
            const OptionKeyEntry& entry = entries[i];
            SetupMappingEntry(m_checks60[0] * 2 + m_checks60[3],
                              static_cast<int>(GetNumber(i, m_devices70[m_checks60[0]].kind00)) - 1, entry.text0c,
                              entry.value00, m_devices70[m_checks60[0]].text_kind28);
        }
    }
    DeleteDialog();
    m_update88 = &OptionKeyConfig::UpdateNone;
}

void OptionKeyConfig::UpdateSave() {
    if (!m_owner40->m_obj728->IsSuspended()) return;
    const bool is_decided = m_owner40->m_obj728->GetMenuFlag2() != 0;
    const bool is_canceled = sub_14066d5b0(m_owner40->m_obj728) != 0;
    DeleteDialog();
    if (is_decided) {
        if (!HasAllKeys()) {
            AskWithoutAllKeys();
            return;
        }
        Save();
    }
    if (!is_canceled) {
        Load();
        ForceQuit();
        Common::g_141568158->ApplyPlayerSettings();
        Common::g_141568158->ApplyDefaultSettings();
    }
    m_update88 = &OptionKeyConfig::UpdateNone;
}

void OptionKeyConfig::UpdateInputEnd() {
    if (!EndInput()) return;
    const std::vector<OptionKeyEntry>& entries = m_devices70[m_device48].players30[m_player54];
    int i = 0;
    for (const OptionKeyEntry& entry : entries) {
        if (m_input5c == entry.value00 && i != m_entry58 && (entry.shared18 == 0 || i != entry.shared18)) {
            OpenDialog(2, L"QLOC_REASSIGN_KEY");
            m_update88 = &OptionKeyConfig::UpdateReassign;
            return;
        }
        ++i;
    }
    SetInput();
}

bool OptionKeyConfig::ClearSame(bool is_forced) {
    std::vector<OptionKeyEntry>& entries = m_devices70[m_device48].players30[m_player54];
    int i = 0;
    for (OptionKeyEntry& entry : entries) {
        if (m_input5c == entry.value00 && i != m_entry58 && (entry.shared18 == 0 || i != entry.shared18)) {
            if (!is_forced) return false;
            entry.value00 = -1;
            SetupMappingEntry(m_device48 * 2 + m_player54,
                              static_cast<int>(GetNumber(i, m_devices70[m_device48].kind00)) - 1, entry.text0c, -1,
                              m_devices70[m_device48].text_kind28);
            if (entry.type10 == OptionKeyEntry::TYPE_AXIS) {
                OptionKeyEntry& other = entries[entry.shared18];
                other.value00 = -1;
                SetupMappingEntry(m_device48 * 2 + m_player54, static_cast<int>(entry.shared18), other.text0c, -1,
                                  m_devices70[m_device48].text_kind28);
            }
        }
        ++i;
    }
    return true;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
