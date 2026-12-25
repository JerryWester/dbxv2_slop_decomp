#pragma once
#include "Game/Common/InputMgr.h"
#include <cstdint>
#include <string>
#include <vector>

namespace XG {
namespace Game {
namespace Common { struct OggyUiPrefix; }
namespace Menu {
class MenuOptionHud;

// One action of a device and the key, button or axis it has.
struct OptionKeyEntry {
    enum Type { TYPE_BUTTON = 1, TYPE_AXIS = 2 };

    int value00;                  // key, button or axis (its direction is the sign); -1: none
    int saved04;                  // the same as it is in use
    unsigned char unknown08[8];
    int type10;
    int unknown14;
    std::size_t shared18;         // number of another action that may have the same key, 0: none
    unsigned char unknown20[8];
    unsigned char is_fixed28;     // the player cannot change it
};
static_assert(sizeof(OptionKeyEntry) == 0x30, "stride of the actions");

// The keyboard or a pad with the settings of both players.
struct OptionKeyDevice {
    enum Kind { KIND_KEYBOARD = 0, KIND_XINPUT = 1, KIND_PAD = 2 };

    int kind00;
    int pad04;
    std::wstring name08;                       // GUESS
    unsigned char unknown28[8];
    std::vector<OptionKeyEntry> players30[2];
    GUID instance60;                           // of a KIND_PAD
    unsigned char unknown70[8];
    int pad78;
    int unknown7c;
    std::vector<int> changed80;                // numbers of the changed actions
};
static_assert(sizeof(OptionKeyDevice) == 0x98, "stride of the devices");

// The page of the option HUD that assigns keys and buttons. The page waits in
// m_update88, a function for each step, which are called once per frame.
// GUESS: all names; the class has no RTTI. The texts and movie functions begin
// with QLOC.
struct OptionKeyConfig {
    typedef void (OptionKeyConfig::*Update)();

    bool HasAllKeys() const;            // 0x1406a0840, whether every action has a key
    void Load();                        // 0x1406a0890
    bool FindPadInput();                // 0x1406a0910, for a KIND_PAD
    bool FindXInput();                  // 0x1406a0b30, for a KIND_XINPUT
    // The settings that the actions of one player make up.
    void MakePadConfig(const std::vector<OptionKeyEntry>& entries, Common::InputMgr::PadConfig* out);  // 0x1406a0cc0
    bool EndInput();                    // 0x1406a0dc0, once all buttons are released
    void Save();                        // 0x1406a1410
    void AskWithoutAllKeys();           // 0x1406a2df0

    // The steps.
    void UpdateNone() {}                // 0x14001f580, folded
    void UpdateFixed();                 // 0x1406a3260
    void UpdateQuit();                  // 0x1406a32c0
    void UpdateWithoutAllKeys();        // 0x1406a3320
    void UpdateReassign();              // 0x1406a3380
    void UpdateInput();                 // 0x1406a3400
    void UpdateDefault();               // 0x1406a3530
    void UpdateSave();                  // 0x1406a3710
    void UpdateInputEnd();              // 0x1406a3820

    void SetInput();                    // 0x1406a0710, gives the action what was pressed
    void AddPads();                     // 0x1406a1930
    void Show(int first, int second);   // 0x1406a2300
    void AddKeyboard();                 // 0x1406a2700
    void AddXInput();                   // 0x1406a2a40
    void ClearSame(bool is_shown);      // 0x1406a3950

    void SetKeyBindingMode(double mode);
    void OpenDialog(int mode, const wchar_t* key);
    void DeleteDialog();
    bool FindKey();
    void ForceQuit();

    bool m_isDefault00;
    std::uintptr_t m_setupMappingEntry08;  // functions of the movie, see OptionHudSub458::sub_1406a0ed0
    std::uintptr_t m_addSpinText10;
    std::uintptr_t m_registPlayerData18;
    std::uintptr_t m_registerController20;
    std::uintptr_t m_setKeyBindingMode28;
    std::uintptr_t m_forceQuit30;
    Common::OggyUiPrefix* m_ui38;
    MenuOptionHud* m_owner40;
    // The action to change, from the movie.
    int m_device48;
    int m_kind4c;
    int m_number50;                     // as the movie counts, 4 and 5 are the right stick
    int m_player54;
    int m_entry58;
    int m_input5c;                      // what was pressed for it
    int m_checks60[4];                  // the arguments of sub_1406a3090
    std::vector<OptionKeyDevice> m_devices70;
    Update m_update88;
    unsigned char m_unknown90[8];
    std::wstring m_text98;
};

}  // namespace Menu
}  // namespace Game
}  // namespace XG
