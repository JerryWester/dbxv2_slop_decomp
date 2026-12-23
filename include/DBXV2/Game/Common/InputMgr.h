#pragma once
#include <guiddef.h>
#include <cstring>
#include <map>
#include <string>
#include "Drv/Drv.h"
#include "Drv/Pad/RemapManager.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {

// The key bindings of the players and the button bindings of the pads
// (vtable 0x140fcb528). Pads 0 to 3 and 4 to 7 are two kinds of devices; only
// the second kind goes through Drv::Pad::Remap. GUESS: all method and member
// names; the class name comes from RTTI.
class InputMgr : public Singleton<InputMgr> {
public:
    enum { PLAYER_NUM = 2, KEY_NUM = 23, KEY_PAUSE = 22, PAD_NUM = 8, PAD_BUTTON_NUM = 16, PAD_AXIS_NUM = 4 };

    // One key per action, in the order of the names in key_config.ini.
    struct KeyConfig {
        unsigned int keys[KEY_NUM];
    };

    struct PadConfig {
        struct Axis {
            int index;  // physical axis
            int center;
            int scale;
        };

        PadConfig() {
            std::memset(this, 0, 0x70);
            is_default = 0;
        }

        int buttons[PAD_BUTTON_NUM];  // physical button of each action
        Axis axes[PAD_AXIS_NUM];      // +0x40
        int is_default;               // +0x70
    };

    // The pad a player uses.
    struct PlayerPad {
        PlayerPad() : pad(-1) { std::memset(&product, 0, sizeof(product)); }

        int pad;
        GUID product;
    };

    InputMgr();
    virtual ~InputMgr();

    void ConvertScanToVirtual(const unsigned int* scan, unsigned int* out);
    void ConvertToRemap(const PadConfig& config, Drv::Pad::Remap& remap);
    void RegisterRemaps(int pad1, int pad2);
    void ApplyRemap();
    int GetPadType(int pad);
    static int GetPadKind(int pad);  // 0: pads 0 to 3, 1: pads 4 to 7, 2: others
    void GetDefaultKeys(KeyConfig& out);
    void GetDefaultScanKeys(KeyConfig& out);
    void GetDefaultPadConfig(PadConfig& out, int pad);
    void GetDefaultPadConfig(PadConfig& out);
    KeyConfig& GetKeys(int player);
    KeyConfig& GetScanKeys(int player);
    void ReadScanKeys(int player, KeyConfig& out);  // 0x1402f22b0, from key_config.ini
    int GetCurrentPadType();
    int GetControlType();  // 0x1402f2460, 2: keyboard
    int GetCurrentPad() const { return m_current_pad; }
    int IsChanged() const { return m_is_changed; }
    void ClearChanged() { m_is_changed = 0; }
    const char* const* GetPadNames(int index);
    PadConfig& GetPadConfig(int player, int pad);
    int GetPadNum();  // pads of the second kind
    int IsCurrentKind1();
    int IsCurrentType4or5();
    int IsCurrentKind2();
    int IsCurrentKind0();
    int LoadKeys(int player, KeyConfig& scan, bool apply);
    void ConvertFromRemap(const Drv::Pad::Remap& remap, PadConfig& out);
    void SaveKeys(int player, const KeyConfig& scan);
    void SetKeys(int player, const KeyConfig& keys, bool without_saving);
    void SetCurrentPad(int pad);
    void SetPlayerPad(int player, int pad);

private:
    KeyConfig m_keys[PLAYER_NUM];                            // +0x08, virtual keys
    KeyConfig m_scan_keys[PLAYER_NUM];                       // +0xc0, scan codes
    PadConfig m_pads[PAD_NUM][PLAYER_NUM];                   // +0x178
    std::map<int, std::map<std::string, PadConfig>> m_saved;  // +0x8b8
    int m_current_pad;                                       // +0x8c8
    int m_is_changed;                                        // +0x8cc
    PlayerPad m_player_pads[PLAYER_NUM];                     // +0x8d0
};
static_assert(sizeof(InputMgr::PadConfig) == 0x74, "stride of the pad settings");
static_assert(sizeof(InputMgr) == 0x8f8, "last member at +0x8e4");

}  // namespace Common
}  // namespace Game
}  // namespace XG
