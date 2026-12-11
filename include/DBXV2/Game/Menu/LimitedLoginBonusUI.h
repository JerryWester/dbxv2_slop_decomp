#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
struct LoginBonusTextState;

// GUESS: nominal view names. The owned inner container has three pointer
// words and 12-byte elements; its copy/destructor providers remain external.
struct LimitedBonusItems {
    LimitedBonusItems(const LimitedBonusItems&);
    ~LimitedBonusItems();
    LimitedBonusItems& operator=(const LimitedBonusItems&);
    void* first;
    void* last;
    void* capacity;
};
struct LimitedBonusDay {
    LimitedBonusItems items;
    int value18;
    int value1c;
};
struct LimitedBonusDatePrefix { unsigned int opaque00[4]; };
struct LimitedBonusInfo {
    int requested_day;
    int selected_day;
    LimitedBonusDatePrefix start;
    LimitedBonusDatePrefix end;
    int value28;
    int value2c;
    std::vector<LimitedBonusDay> days;
    int value48;
};
static_assert(sizeof(LimitedBonusDay) == 0x20, "observed outer record stride");
static_assert(sizeof(LimitedBonusInfo) == 0x50, "required copied input view");

// Borrowed release ABI for the owned visual references. Their concrete
// middleware types and remaining methods are outside this game-side unit.
struct LimitedBonusVisualPrefix {
    struct Interface { void (*release)(LimitedBonusVisualPrefix* self); };
    const Interface* interface;
};

class LimitedLoginBonusUI : public OggyBaseSe {
public:
    LimitedLoginBonusUI(const LimitedBonusInfo& info, int option);
    ~LimitedLoginBonusUI() override;
    void vf03() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override; // Shared external entry.
    void vf13(const OggyEventPrefix* event) override; // Shared external entry.

private:
    std::uintptr_t m_members1f0[20];
    LimitedBonusInfo m_info290;
    int m_visible_count2e0;
    int m_value2e4;
    int m_selected2e8;
    int m_scroll2ec;
    int m_option2f0;
    LoginBonusTextState* m_text2f8;
    Battle::CharacterFileHandle* m_file300;
    LimitedBonusVisualPrefix* m_visual308;
    Battle::CharacterFileHandle* m_file310;
    LimitedBonusVisualPrefix* m_visual318;
    Battle::CharacterFileHandle* m_file320;
    LimitedBonusVisualPrefix* m_visual328;
};
}}}  // namespace XG::Game::Menu
