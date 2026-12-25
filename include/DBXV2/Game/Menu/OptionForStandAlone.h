#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <vector>  // also std::wstring, without <string>: docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// Single-row spin control with a title (OPTION_FOR_STANDALONE.iggy). It is
// OptionForGallery plus a title function and an option_text message file. RTTI
// names Menu::OggyBaseSe as the only parent; own virtuals are ??_G and vf09.
// The member handles carry the movie's function names; the other method and
// member names are GUESSES.
// The implicit destructor is inlined in ??_G 0x140588ca0.
class OptionForStandAlone : public OggyBaseSe {
public:
    OptionForStandAlone();              // 0x140588a50
    void vf09(float elapsed) override;  // 0x140589200
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }

    void AddItem(const wchar_t* text);  // 0x140588cf0
    void SetTexts();                    // 0x140588e90
    void SelectNext();                  // 0x140589030
    void SelectPrev();                  // 0x1405890a0
    void SelectItem(int index);         // 0x140589110

private:
    // No out-of-line copy exists.
    template <std::size_t Count>
    void CallText(const std::uintptr_t& member, const wchar_t* text);

    std::uintptr_t m_start1f0;
    std::uintptr_t m_is_wait1f8;
    std::uintptr_t m_end200;
    std::uintptr_t m_is_end_comp208;
    std::uintptr_t m_set_spin_name210;
    std::uintptr_t m_select_item218;
    std::uintptr_t m_select_item_prev220;
    std::uintptr_t m_select_item_next228;
    std::uintptr_t m_set_title_name230;
    int m_index;                        // +0x238
    std::vector<std::wstring> m_items;  // +0x240
};
}}}  // namespace XG::Game::Menu
