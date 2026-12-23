#pragma once

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Menu {
class ButtonGuide;
}
namespace Battle {

// The help on the buttons during a figure battle (vtable 0x14111cae8). GUESS:
// all names but that of the class.
class TtlHudCommand {
public:
    TtlHudCommand();           // 0x140874c40
    virtual ~TtlHudCommand();  // 0x140874cc0

    void Draw(Eva::EmDrawContext* context);  // 0x140874d60
    void Clear();                            // 0x140874da0
    void Reset();                            // 0x140874dd0
    void Show();                             // 0x140874e10, the last help again
    void Set(int guide);                     // 0x140874e60

private:
    static const int s_guides[];

    Menu::ButtonGuide* m_guide08;
    int m_index10;  // -1: none yet
    int m_is_shown14;
    int m_unk18[2];
};
static_assert(sizeof(TtlHudCommand) == 0x20, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
