#pragma once

namespace XG {
namespace Game {
namespace Lobby {

// The vehicle of a lobby character (ILobbyChara +0x610). It has no vtable; the
// class name comes from the std::bind types in its RTTI. Only the queries the
// character states use are declared, and their names are GUESSES.
class CharaRide {
public:
    float GetVerticalSpeed();  // 0x1402cc1c0 (folded)
    int GetUnk38();            // 0x140047790 (folded)
    float GetHeight();         // 0x1404a02c0
    float GetSpeedRate();      // 0x1404a0340
    int IsCrashed();           // 0x1404a0620
    int CanChange();           // 0x1404a06b0
    int IsStarting();          // 0x1404a06c0
    int IsRiding();            // 0x1404a06d0
    int IsEnding();            // 0x1404a06e0
};

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
