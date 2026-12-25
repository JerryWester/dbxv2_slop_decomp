#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace XG {
namespace Afx {
class IFramework;
struct DisplayDesc;
}
namespace Game {
namespace Common {
struct OggyUiPrefix;
namespace System {
struct RenderSettingDesc;
}
}
namespace Menu {
class MenuOptionHud;

// One setting of the page: the number of the chosen text.
struct OptionDisplayRow {
    int value00;
    int saved04;  // as it is in use
    int default08;
    int pad0c;
    std::vector<std::wstring> texts10;
};
static_assert(sizeof(OptionDisplayRow) == 0x28, "stride of the rows");

struct OptionDisplayRate {
    unsigned int numerator;
    unsigned int denominator;
};

// A resolution of the monitor and its refresh rates.
struct OptionDisplayMode {
    unsigned int width;
    unsigned int height;
    std::vector<OptionDisplayRate> rates08;
};
static_assert(sizeof(OptionDisplayMode) == 0x20, "stride of the resolutions");

// The page of the option HUD with the display settings. It works like
// OptionKeyConfig, with a function for each step in m_update2f8.
// GUESS: all names; the class has no RTTI.
struct OptionDisplayConfig {
    typedef void (OptionDisplayConfig::*Update)();
    enum {
        ROW_RESOLUTION = 0,
        ROW_REFRESH_RATE = 1,
        ROW_VSYNC = 3,
        ROW_UPDATE_RATE = 4,        // 0: 30, 1: 60, 2: 150 frames per second
        ROW_CHARACTER_LIMIT = 14,   // RenderSettingDesc::unk20, the key Graphics/Quality/CharactersLimit
        ROW_NUM = 17,
        ROW_SECOND_PAGE = 8,        // first row of the page for the quality
    };

    explicit OptionDisplayConfig(MenuOptionHud* owner)
        : m_unknown00(0),
          m_ui08(nullptr),
          m_owner10(owner),
          m_addSpinText18(0),
          m_unknown20(0),
          m_registButton28(0),
          m_forceQuit30(0),
          m_update2f8(&OptionDisplayConfig::UpdateNone),
          m_isChanged300(false) {}

    void ForceQuit();                   // 0x14069c690
    void ResetRows();                   // 0x14069cde0
    void ShowRows();                    // 0x14069d050
    void AddSpinTexts(int row, int num, const std::vector<std::wstring>& texts, int page);  // 0x14069d3a0
    void ShowSpinTexts(int row, int num, const std::vector<std::wstring>& texts, int page);
    void LoadCharacterLimit(const Common::System::RenderSettingDesc& settings);             // 0x14069d4c0
    void SetDefaults();                 // 0x14069d7a0
    void LoadUpdateRate(Afx::IFramework* framework);  // 0x14069efb0
    // Writes both to the profile and applies them.
    void Save(Afx::IFramework* framework, const Afx::DisplayDesc& display,
              const Common::System::RenderSettingDesc& settings);  // 0x14069f330
    void UpdateNone() {}                // 0x14001f580, folded

    bool IsEnabled(int row) const;
    void RegistPlayers();
    void RegistButton(int button, int kind, int count, int maximum, int value, int is_enabled, int name, int page);

    int m_unknown00;                    // 2: the update rate and row 7 can be changed
    int m_pad04;
    Common::OggyUiPrefix* m_ui08;
    MenuOptionHud* m_owner10;
    std::uintptr_t m_addSpinText18;     // functions of the movie
    std::uintptr_t m_unknown20;
    std::uintptr_t m_registButton28;
    std::uintptr_t m_forceQuit30;
    std::vector<OptionDisplayMode> m_modes38;
    OptionDisplayRow m_rows50[ROW_NUM];
    Update m_update2f8;
    bool m_isChanged300;
};
static_assert(sizeof(OptionDisplayConfig) == 0x308, "size of the allocation");

unsigned int sub_14069c6d0();  // a number of the engine plus 1, at least 4

}  // namespace Menu
}  // namespace Game
}  // namespace XG
