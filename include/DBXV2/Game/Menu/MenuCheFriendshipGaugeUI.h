#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: name and members. What the gauge shows at the start.
struct CheFriendshipGaugeParam {
    int level;
    int value;
};

// Friendship gauge of a character in the lobby (FRIENDSHIP_GAUGE.iggy). RTTI
// names OggyBaseSe as the direct base. Own virtuals: ??_G, vf09, vf11, vf16
// and vf17. GUESS: method and member names.
class MenuCheFriendshipGaugeUI : public OggyBaseSe {
public:
    explicit MenuCheFriendshipGaugeUI(const CheFriendshipGaugeParam& param);  // 0x1404e5e30
    ~MenuCheFriendshipGaugeUI() override;              // inlined in ??_G 0x1404e6010
    void vf09(float elapsed) override;                 // 0x1404e6340
    void vf11(Eva::EmDrawContext* context) override;   // 0x1404e6250
    void vf13(const OggyEventPrefix*) override {
        SetMenuFlagMask(2, 1);
        SetMenuFlagMask(1, 1);
    }
    void vf16(const OggyEventPrefix* event) override;  // 0x1404e6080
    void vf17(const OggyEventPrefix* event) override;  // 0x1404e6230

    void SetResult(int level, int value);  // 0x1404e62f0
    void ClearSlot6();                     // 0x1404e62c0, the meaning of the slot is open

private:
    CheFriendshipGaugeParam m_param;  // +0x1f0
    // Both pairs start as the parameter's level and value; the listed
    // functions do not read them back.
    int m_level1f8;
    int m_value1fc;
    int m_level200;
    int m_value204;
    int m_is_busy208;  // set with every request, the movie writes it back
    void* m_sound210;
    void* m_sound218;
};
static_assert(sizeof(MenuCheFriendshipGaugeUI) == 0x220, "end of the sounds");
}}}  // namespace XG::Game::Menu
