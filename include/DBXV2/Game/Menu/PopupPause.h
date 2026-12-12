#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Pause popup (POPUP_PAUSE.iggy) with up to six choices. RTTI names
// Menu::OggyBaseSe as the only parent; owners allocate 0x2c0 bytes. Own
// virtuals: ??_G, vf09, vf14 and vf17. GUESS: method and member names.
class PopupPause : public OggyBaseSe {
public:
    PopupPause();                                      // 0x140675b40
    ~PopupPause() override {}                          // inlined in ??_G 0x140675c30
    void vf09(float elapsed) override;                 // 0x140676670
    void vf14(const OggyEventPrefix* event) override;  // 0x140675ca0
    void vf17(const OggyEventPrefix* event) override;  // 0x140675cd0

    void RaiseSlot13();                                // 0x140675cf0
    int GetSelectedItem() const;                       // 0x140676080
    int IsDecided() const;                             // 0x1406760a0
    // Opens the given mode with a per-choice enable list; missing entries are
    // enabled.
    void OpenWithStates(int mode, const void* messages,
                        const std::vector<int>& enabled, int value);  // 0x1406765d0
    // Fills the six choice texts for a mode. Its pointer types are opaque.
    // Public: TTLRecordDuel::Open calls it directly (#801).
    void Func6760B0(int mode, const void* messages, const void* messages_alt,
                    const void* extra, int value);     // 0x1406760b0, external

private:
    int m_mode1f0;             // +0x1f0, set by Func6760B0
    int m_choice1f4;           // +0x1f4, choice reported by the movie
    std::wstring m_text1f8[6]; // +0x1f8
    int m_raise2b8;            // +0x2b8, vf09 raises UI slot 13 once
    int m_decided2bc;          // +0x2bc
};
static_assert(sizeof(PopupPause) == 0x2c0, "observed owning allocation");
}}}  // namespace XG::Game::Menu
