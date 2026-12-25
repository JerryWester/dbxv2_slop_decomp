#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// GUESS: name and members. The two flags the CheLevelUp procedure passes in.
struct CheLevelUpParam {
    int level;       // clamped to 1..5
    int is_special;  // selects the second set of voice cues
};

// Friendship level-up banner (FRIENDSHIP_LVUP.iggy) shown by the CheLevelUp
// procedure. RTTI names OggyBaseSe as the direct base. Own virtuals: ??_G,
// vf09 and vf16. GUESS: method and member names.
class MenuCheLevelUpUI : public OggyBaseSe {
public:
    explicit MenuCheLevelUpUI(const CheLevelUpParam& param);  // 0x1404e8c30
    ~MenuCheLevelUpUI() override;                             // inlined in ??_G 0x1404e8de0
    void vf09(float elapsed) override;                        // 0x1404e8f80
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix*) override {
        SetMenuFlagMask(2, 1);
        SetMenuFlagMask(1, 1);
    }
    void vf16(const OggyEventPrefix* event) override;         // 0x1404e8e60

    void Close();  // 0x1404e8f50

private:
    CheLevelUpParam m_param;  // +0x1f0
    int m_closing;            // +0x1f8
    void* m_voice_sound;      // +0x200
    void* m_sound208;         // +0x208, played with cue 0
    void* m_sound210;         // +0x210, played with cue 1
    unsigned char m_unknown218[8];  // not touched by the listed functions
};
static_assert(sizeof(MenuCheLevelUpUI) == 0x220, "observed level-up allocation");
}}}  // namespace XG::Game::Menu
