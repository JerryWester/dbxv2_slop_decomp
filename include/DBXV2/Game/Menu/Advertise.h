#pragma once

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Menu {

// Shows the logos (class name from RTTI, allocated with 0xb8 bytes). Only what
// Menu::Logo calls is declared; no body was read, so the names are guesses
// from those calls.
class Advertise {
public:
    Advertise();                             // 0x1404dcd00
    ~Advertise();                            // 0x1404dd250
    void Release();                          // 0x1404dd2e0
    void Draw(Eva::EmDrawContext* context);  // 0x1404dd300
    int IsFinished();                        // 0x1404dd600
    void Update();                           // 0x1404dd610

private:
    unsigned char m_unk00[0xb8];
};
static_assert(sizeof(Advertise) == 0xb8, "allocation in Logo");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
