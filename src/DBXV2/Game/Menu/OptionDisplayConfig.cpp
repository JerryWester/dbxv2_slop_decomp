#include "Game/Menu/OptionDisplayConfig.h"
#include <algorithm>
#include <cmath>
#include <cwchar>
#include "Afx/IFramework.h"
#include "Afx/Profile.h"
#include "GE/Device.h"
#include "Game/Common/System/RenderSettings.h"
#include "Game/Menu/MenuOptionHud.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Menu {

static inline void SetNumber(Common::OggyUiNumberPrefix& value, double number) {
    value.type = 4;
    value.number = number;
}

OptionHudSub460::OptionHudSub460(MenuOptionHud* owner) : m_config(new OptionDisplayConfig(owner)) {}

OptionHudSub460::~OptionHudSub460() { delete m_config; }

bool OptionHudSub460::IsChanged() const { return m_config->m_isChanged300; }

void OptionHudSub460::Update() { (m_config->*m_config->m_update2f8)(); }

void OptionDisplayConfig::ForceQuit() {
    m_ui08->interface->set_member(m_ui08, m_forceQuit30, nullptr, 0, nullptr);
    m_update2f8 = &OptionDisplayConfig::UpdateNone;
}

unsigned int sub_14069c6d0() {
    const unsigned int num = GE::Engine::GetInstance()->vf15() + 1;
    return num < 4 ? 4 : num;
}

inline bool OptionDisplayConfig::IsEnabled(int row) const {
    switch (row) {
    case ROW_UPDATE_RATE:
    case 7:
        return m_unknown00 == 2;
    }
    return true;
}

void OptionDisplayConfig::ResetRows() {
    for (int i = 0; i < sizeof(m_rows50) / sizeof(m_rows50[0]); ++i) {
        if (!IsEnabled(i)) continue;
        OptionDisplayRow& row = m_rows50[i];
        row.value00 = row.default08;
    }
}

// AddSpinTexts as the game expands it in ShowRows.
__forceinline void OptionDisplayConfig::ShowSpinTexts(int row, int num, const std::vector<std::wstring>& texts, int page) {
    for (int i = 0; i < num; ++i) {
        Common::OggyUiNumberPrefix arguments[3];
        SetNumber(arguments[0], row);
        arguments[1].type = 6;
        arguments[1].wide_string = texts[i].c_str();
        arguments[1].length = static_cast<int>(texts[i].size());
        SetNumber(arguments[2], page);
        m_ui08->interface->set_member(m_ui08, m_addSpinText18, nullptr, 3,
                                      reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
    }
}

inline void OptionDisplayConfig::RegistButton(int button, int kind, int count, int maximum, int value, int is_enabled,
                                              int name, int page) {
    Common::OggyUiNumberPrefix arguments[8];
    SetNumber(arguments[0], button);
    SetNumber(arguments[1], kind);
    const wchar_t* key = m_owner10->MakeTextKey(0, 5, name == -1 ? button : name);
    arguments[2].type = 6;
    arguments[2].wide_string = m_owner10->GetText(key);
    arguments[2].length = static_cast<int>(std::wcslen(m_owner10->GetText(key)));
    SetNumber(arguments[3], count);
    SetNumber(arguments[4], maximum);
    SetNumber(arguments[5], value);
    arguments[6].type = 3;
    arguments[6].word = is_enabled;
    SetNumber(arguments[7], page);
    m_ui08->interface->set_member(m_ui08, m_registButton28, nullptr, 8,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
}

inline void OptionDisplayConfig::RegistPlayers() {
    const std::uintptr_t function = m_ui08->interface->lookup(m_ui08, "RegistPlayerData");
    Common::OggyUiNumberPrefix arguments[2];
    SetNumber(arguments[0], 0.0);
    const wchar_t* text = m_owner10->GetText(L"QLOC_OPT_CMN_20_000");
    arguments[1].type = 6;
    arguments[1].wide_string = text;
    arguments[1].length = static_cast<int>(std::wcslen(text));
    m_ui08->interface->set_member(m_ui08, function, nullptr, 2,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
    arguments[0].number = 1.0;
    text = m_owner10->GetText(L"QLOC_OPT_CMN_20_001");
    arguments[1].type = 6;
    arguments[1].wide_string = text;
    arguments[1].length = static_cast<int>(std::wcslen(text));
    m_ui08->interface->set_member(m_ui08, function, nullptr, 2,
                                  reinterpret_cast<const Common::OggyUiValuePrefix*>(arguments));
}

void OptionDisplayConfig::ShowRows() {
    int page = 0;
    for (int i = 0; i < ROW_NUM; ++i) {
        const OptionDisplayRow& row = m_rows50[i];
        const int value = row.value00;
        if (i >= ROW_SECOND_PAGE) page = 1;
        int button = i - ROW_SECOND_PAGE;
        if (i < ROW_SECOND_PAGE) button = i;
        int is_enabled = 1;
        if (page == 0) {
            if (i == ROW_UPDATE_RATE && m_unknown00 != 2) {
                is_enabled = 0;
            } else if (i == 7 && m_unknown00 != 2) {
                is_enabled = 0;
            }
        }
        RegistButton(button, 0, value, value, value, is_enabled, i, page);
        ShowSpinTexts(button, static_cast<int>(row.texts10.size()), row.texts10, page);
    }
    RegistPlayers();
}

void OptionDisplayConfig::AddSpinTexts(int row, int num, const std::vector<std::wstring>& texts, int page) {
    ShowSpinTexts(row, num, texts, page);
}

void OptionDisplayConfig::LoadCharacterLimit(const Common::System::RenderSettingDesc& settings) {
    OptionDisplayRow& row = m_rows50[ROW_CHARACTER_LIMIT];
    switch (settings.unk20) {
    case 70:
        row.value00 = row.saved04 = 2;
        break;
    case 40:
        row.value00 = row.saved04 = 1;
        break;
    case 20:
        row.value00 = row.saved04 = 0;
        break;
    default:
        row.value00 = row.saved04 = 0;
        break;
    }
    row.texts10.push_back(m_owner10->GetText(L"OPT_CMN_09_001"));
    row.texts10.push_back(m_owner10->GetText(L"OPT_CMN_09_002"));
    row.texts10.push_back(m_owner10->GetText(L"OPT_CMN_09_003"));
}

void OptionDisplayConfig::SetDefaults() {
    const Afx::WindowMode desktop = GE::Engine::GetInstance()->vf18();
    int rate = 0;
    int mode = 0;
    for (const OptionDisplayMode& i : m_modes38) {
        if (i.width == desktop.width && i.height == desktop.height) break;
        ++mode;
    }
    // The refresh rate that is nearest to the present one.
    double nearest = 1000000000.0;
    int number = 0;
    for (const OptionDisplayRate& i : m_modes38[mode].rates08) {
        const double difference = std::fabs(static_cast<double>(i.numerator) / i.denominator -
                                            static_cast<double>(static_cast<unsigned int>(desktop.refresh_numerator)) /
                                                static_cast<unsigned int>(desktop.refresh_denominator));
        if (difference < nearest) {
            nearest = difference;
            rate = number;
        }
        ++number;
    }
    m_rows50[ROW_REFRESH_RATE].default08 = rate;
    m_rows50[ROW_RESOLUTION].default08 = mode;
    m_rows50[2].default08 = 1;
    m_rows50[ROW_VSYNC].default08 = 1;
    m_rows50[ROW_UPDATE_RATE].default08 = 1;
    m_rows50[5].default08 = 1;
    m_rows50[6].default08 = 1;
    m_rows50[7].default08 = 0;
    m_rows50[8].default08 = 1;
    m_rows50[9].default08 = 1;
    m_rows50[10].default08 = 1;
    m_rows50[11].default08 = 1;
    m_rows50[12].default08 = 1;
    m_rows50[13].default08 = 1;
    m_rows50[ROW_CHARACTER_LIMIT].default08 = 1;
    m_rows50[15].default08 = 1;
    m_rows50[16].default08 = 1;
}

void OptionDisplayConfig::LoadUpdateRate(Afx::IFramework* framework) {
    const unsigned int value = static_cast<unsigned int>((*framework->DoGetProfile())["Graphics/Display/UpdateRate"].GetInt());
    OptionDisplayRow& row = m_rows50[ROW_UPDATE_RATE];
    row.value00 = row.saved04 = value > 2 ? 0 : value;
    row.texts10.push_back(m_owner10->GetText(L"OPT_CMN_07_000"));
    row.texts10.push_back(m_owner10->GetText(L"OPT_CMN_07_001"));
    row.texts10.push_back(m_owner10->GetText(L"OPT_CMN_07_002"));
}

void OptionDisplayConfig::Save(Afx::IFramework* framework, const Afx::DisplayDesc& display,
                               const Common::System::RenderSettingDesc& settings) {
    (*framework->DoGetProfile())["Graphics/Display/Width"].SetInt(static_cast<int>(display.windows[0].width));
    (*framework->DoGetProfile())["Graphics/Display/Height"].SetInt(static_cast<int>(display.windows[0].height));
    (*framework->DoGetProfile())["Graphics/Display/RefreshRateNumerator"].SetFloat(display.windows[0].refresh_numerator);
    (*framework->DoGetProfile())["Graphics/Display/RefreshRateDenominator"].SetFloat(display.windows[0].refresh_denominator);
    (*framework->DoGetProfile())["Graphics/Display/FullScreen"].SetInt(display.fullscreen);
    int rate = static_cast<int>(display.refresh_rate);
    if (rate == 150) {
        rate = 2;
    } else if (rate == 60) {
        rate = 1;
    } else if (rate == 30) {
        rate = 0;
    }
    (*framework->DoGetProfile())["Graphics/Display/UpdateRate"].SetInt(rate);
    (*framework->DoGetProfile())["Graphics/VSyncInterval"].SetInt(m_rows50[ROW_VSYNC].value00);
    Common::System::RenderSettings::SetDesc(settings);
    Common::System::RenderSettings::SaveProfile(*framework->DoGetProfile());
    framework->SetDisplayDesc(display);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
