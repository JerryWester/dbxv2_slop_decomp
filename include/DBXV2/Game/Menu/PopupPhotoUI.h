#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
// GUESS: name. Borrowed description of the popup, filled by the owner.
struct PopupPhotoSetup {
    const wchar_t* title;               // +0x00, message key
    const wchar_t* const* button_keys;  // +0x08, one message key per button
    const wchar_t* const* spin_keys[9]; // +0x10, message keys of each button's values
    int button_count;                   // +0x58
    const int* spin_counts;             // +0x60, number of values per button
    const int* selected;                // +0x68, nine selected value indices
};
static_assert(sizeof(PopupPhotoSetup) == 0x70, "observed popup setup prefix");

// Photo setting popup: a list of buttons, each with a spin control. RTTI names
// Menu::OggyBaseSe as the only parent; own virtuals are ??_G, vf09 and vf17.
// Slot 13 is the body folded with DArtBookMainUI::vf13 (0x1404c3ac0) and slot
// 14 a folded empty body. The member handles carry the movie's function names;
// the other method and member names are GUESSES.
class PopupPhotoUI : public OggyBaseSe {
public:
    explicit PopupPhotoUI(const PopupPhotoSetup* setup);  // 0x1407af090
    // Defined here: the only retail copy is inlined in ??_G 0x1407af260.
    ~PopupPhotoUI() override;
    void vf09(float elapsed) override;                 // 0x1407af3a0
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix* event) override;  // folded, external
    void vf14(const OggyEventPrefix* event) override;  // folded, external
    void vf17(const OggyEventPrefix* event) override;  // 0x1407af2c0

    int TakeValue(unsigned int index);                 // 0x1407af380

private:
    void SetupMovie();                                 // 0x1407af4d0

    const PopupPhotoSetup* m_setup1f0;
    int m_values1f8[9];
    int m_changed21c;  // set by the movie's send_setting event
    std::uintptr_t m_set_title_text220;
    std::uintptr_t m_set_button_num228;
    std::uintptr_t m_set_spin_num230;
    std::uintptr_t m_set_button_text238;
    std::uintptr_t m_set_spin_text240;
    std::uintptr_t m_set_select_spin248;
};

void sub_14066dbd0(OggyBase* self);  // GUESS: helper name, external

inline PopupPhotoUI::~PopupPhotoUI() {
    sub_14066dbd0(this);
    vf04();
}
}}}  // namespace XG::Game::Menu
