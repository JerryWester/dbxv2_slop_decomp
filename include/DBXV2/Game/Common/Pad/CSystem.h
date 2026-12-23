#pragma once
#include "Drv/Pad/PadModule.h"
#include "XG/Singleton.h"
#include <memory>
#include <vector>

namespace XG { namespace Game { namespace Common { namespace Pad {

// RTTI: Singleton<CSystem> (vtable 0x140fca958). Adds the pads of the driver
// up to what the players press. GUESS: all method and member names.
class CSystem : public Singleton<CSystem> {
public:
    CSystem();                             // 0x1402ee150
    ~CSystem() override {}                 // ??_G 0x1402ee440

    void Update();                         // 0x1402ee7b0, once per frame
    void SetMode(int uses_all_pads, int takes_menu_button);  // 0x1402ee750
    void SetPad(int pad);                  // 0x1402ee780, uses this pad only

    unsigned int GetCancelButton();        // 0x1402ee580
    unsigned int GetDecideButton();        // 0x1402ee5c0

    // The input of a player: 0, 1, or an input at rest for any other number.
    // Not written, like 0x1402ee590: it asks the account service.
    const Drv::Pad::Input& sub_1402ee5d0(unsigned int player);

private:
    static void SetButtons(Drv::Pad::Input* input, unsigned int buttons, unsigned int last_buttons,
                           unsigned int last_pressed);  // 0x1402ee4b0
    static void Clear(Drv::Pad::Input* input);          // 0x1402ee620

    struct Shared {
        Drv::Pad::Input players[2];
        Drv::Pad::Input none;        // +0x1f0
        int uses_all_pads;           // +0x2e8
        int takes_menu_button;       // +0x2ec, when no pad is used
        int pad;                     // +0x2f0, -1: none in particular
    };
    static_assert(sizeof(Shared) == 0x2f4, "observed allocation");

    std::unique_ptr<Shared> m_shared;
};

// GUESS: all names. Without a player the first one is meant.
int FindMovedAxis(const std::vector<int>& pads, int* value);  // 0x1402eeac0, -1: none
const Drv::DeviceStatus kConnected = static_cast<Drv::DeviceStatus>(1);

// -1: none. Defined here because IsAnythingUsed expands it; the copy that the
// key settings call is 0x1402eecc0.
inline int FindPressedButton(const std::vector<int>& pads) {
    for (std::vector<int>::const_iterator it = pads.begin(); it != pads.end(); ++it) {
        if (Drv::Pad::GetStatus(*it) == kConnected) {
            const Drv::Pad::Input& input = Drv::Pad::GetRawInput(*it);
            for (unsigned int i = 0; i < 32; ++i) {
                if (input.pressed & (0x10000 << i)) return i + 16;
            }
            for (unsigned int i = 0; i < 4; ++i) {
                if (input.pressed & (1 << i)) return i;
            }
        }
    }
    return -1;
}

int IsAnythingUsed();                                         // 0x1402eed40, -1: nothing, else 0
const Drv::Pad::Input& GetInput(int player);                  // 0x1402eeeb0
const Drv::Pad::Input& GetInput();                            // 0x1402eeec0
int FindConnectedPad();                                       // 0x1402eeed0, -1: none
int IsHeld(unsigned int buttons);                             // 0x1402eef20
int IsPressed(int player, unsigned int buttons);              // 0x1402eef50
int IsPressed(unsigned int buttons);                          // 0x1402eef80
int FindPadPressed(unsigned int buttons);                     // 0x1402eefb0, -1: none
int IsRepeated(unsigned int buttons);                         // 0x1402ef020
int FindPadHeld(unsigned int buttons);                        // 0x1402ef050, -1: none
int IsCancelPressed(int player);                              // 0x1402ef0c0
int IsCancelPressed();                                        // 0x1402ef100
int IsDecidePressed(int player);                              // 0x1402ef140
int IsDecidePressed();                                        // 0x1402ef180
int IsDownPressed();                                          // 0x1402ef1c0
int IsDownRepeated();                                         // 0x1402ef1e0, not while up is held
int IsLeftHeld();                                             // 0x1402ef230
int IsLeftPressed();                                          // 0x1402ef250
int IsLeftRepeated();                                         // 0x1402ef270, not while right is held
int IsRightHeld();                                            // 0x1402ef2c0
int IsRightPressed();                                         // 0x1402ef2e0
int IsRightRepeated();                                        // 0x1402ef300, not while left is held
int IsUpPressed();                                            // 0x1402ef350
int IsUpRepeated();                                           // 0x1402ef370, not while down is held

}}}}  // namespace XG::Game::Common::Pad
