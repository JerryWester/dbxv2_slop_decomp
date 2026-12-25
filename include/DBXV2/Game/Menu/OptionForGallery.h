#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <vector>  // also std::wstring, without <string>: docs/matching_idioms.md

namespace XG { namespace Game { namespace Menu {
// Single-row spin control shown over the gallery (OPTION_FOR_GALLERY.iggy),
// driven by LoadBGCustom. RTTI names Menu::OggyBaseSe as the only parent; own
// virtuals are ??_G and vf09. The member handles carry the movie's function
// names; the other method and member names are GUESSES.
// The implicit destructor is inlined in ??_G 0x1405883b0.
class OptionForGallery : public OggyBaseSe {
public:
    OptionForGallery();                     // 0x140588190
    void vf09(float elapsed) override;      // 0x140588900
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }

    void AddItem(const wchar_t* text);      // 0x140588400
    void End();                             // 0x1405885a0
    int IsEndComp();                        // 0x1405885e0
    int IsWait();                           // 0x140588630
    void SelectNext();                      // 0x140588680
    void SelectPrev();                      // 0x1405886f0
    void SelectItem(int index);             // 0x140588760
    void SetSpinName(const wchar_t* text);  // 0x140588850

private:
    // No out-of-line copies exist.
    int CallQuery(std::uintptr_t member);
    void CallText(const std::uintptr_t& member, const wchar_t* text);

    std::uintptr_t m_start1f0;
    std::uintptr_t m_is_wait1f8;
    std::uintptr_t m_end200;
    std::uintptr_t m_is_end_comp208;
    std::uintptr_t m_set_spin_name210;
    std::uintptr_t m_select_item218;
    std::uintptr_t m_select_item_prev220;
    std::uintptr_t m_select_item_next228;
    int m_index;                        // +0x230
    std::vector<std::wstring> m_items;  // +0x238
};
}}}  // namespace XG::Game::Menu
