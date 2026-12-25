#pragma once
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Everything the gauge shows, passed in by its owner.
struct FesFriendshipGaugeParam {
    int character;         // +0x00
    int costume;           // +0x04
    std::wstring text_key; // +0x08, looked up in the item-text table
    int level;             // +0x28
    int value;             // +0x2c
};
static_assert(sizeof(FesFriendshipGaugeParam) == 0x30, "gauge parameter layout");

// Friendship gauge of the festival (FES_FRIENDSHIP_GAUGE.iggy). RTTI names
// OggyBaseSe as the direct base. Own virtuals: ??_G, vf09 and vf16.
// GUESS: method and member names.
class MenuFesFriendshipGaugeUI : public OggyBaseSe {
public:
    explicit MenuFesFriendshipGaugeUI(const FesFriendshipGaugeParam& param);  // 0x14050fae0
    ~MenuFesFriendshipGaugeUI() override;              // inlined in ??_G 0x14050fc80
    void vf09(float elapsed) override;                 // 0x14050fdf0
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix*) override {
        SetMenuFlagMask(2, 1);
        SetMenuFlagMask(1, 1);
    }
    void vf16(const OggyEventPrefix* event) override;  // 0x14050fd20

    void SetResult(int level, int value);  // 0x14050fdb0

private:
    FesFriendshipGaugeParam m_param;  // +0x1f0
    std::wstring m_texture_name;      // +0x220, filled by the texture state
    FesReceptionState m_textures;     // +0x240
    // Both pairs start as the parameter's level and value; the listed
    // functions do not read them back.
    int m_level2e0;
    int m_value2e4;
    int m_level2e8;
    int m_value2ec;
    void* m_sound2f0;
    void* m_sound2f8;
};
static_assert(sizeof(MenuFesFriendshipGaugeUI) == 0x300, "observed gauge allocation");
}}}  // namespace XG::Game::Menu
