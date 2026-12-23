#pragma once
#include <string>

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Menu {
class ButtonGuide;
class CmnDialog;
}
namespace Battle {

// The dialog with a hint at the start of a turn (vtable 0x14111d628). GUESS:
// all names but that of the class.
class TtlBtlHudHint {
public:
    TtlBtlHudHint();           // 0x14087f9f0
    virtual ~TtlBtlHudHint();  // 0x14087fa70

    // The hint that is shown in every turn of the battle.
    static void ClearMessage();                    // 0x14087fb80
    static void SetMessage(const wchar_t* label);  // 0x14087fc40

    void Draw(Eva::EmDrawContext* context);  // 0x14087fbb0
    void Reset();                            // 0x14087fbf0
    int Open();                              // 0x14087fc80, whether there is a hint
    void Update(float seconds);              // 0x14087fda0
    int IsFinished();                        // folded: 0x1403a6290

private:
    static std::wstring s_label;

    Menu::CmnDialog* m_dialog08;
    Menu::ButtonGuide* m_guide10;
};
static_assert(sizeof(TtlBtlHudHint) == 0x18, "member size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
