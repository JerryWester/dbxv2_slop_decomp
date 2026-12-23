#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game {
namespace Common { namespace Message { struct MsgData; } }
namespace Menu {
// Scrolling language popup (POPUP_PAUSE_CEBANK.iggy), the twin of PopupPause
// with more rows. RTTI names Menu::OggyBaseSe as the only parent; its owner
// allocates 0x480 bytes. Own virtuals: ??_G, vf09, vf14 and vf17 (slot 17 is
// folded with PopupPause::vf17). GUESS: method and member names.
class PopupPauseScroll : public OggyBaseSe {
public:
    PopupPauseScroll();                                // 0x1406766e0
    ~PopupPauseScroll() override {}                    // inlined in ??_G 0x1406767d0
    void vf09(float elapsed) override;                 // 0x140676d70
    void vf14(const OggyEventPrefix* event) override;  // 0x140676840
    void vf17(const OggyEventPrefix* event) override { // folded into 0x140675cd0
        if (event->value_count >= 1) {
            const EventNumbersPrefix* numbers = reinterpret_cast<const EventNumbersPrefix*>(event);
            if (static_cast<int>(numbers->first.first_number) == 0) {
                m_choice1f4 = static_cast<int>(numbers->second_number);
            }
        }
    }

    // Fills the rows with the languages of the mode. The two pointers without a name are not used; GUESS:
    // their type is that of PopupPause::Func6760B0.
    void Open(int mode, const Common::Message::MsgData* messages, const void*, const void*,
              int choice);                                 // 0x1406768d0
    int GetSelectedItem() const;                       // 0x140676870
    // Short code of a language id ("ja", "en", ...), "dummy" when out of range.
    static const char* GetLanguageCode(int language);  // 0x1406768b0

private:
    int m_mode1f0;              // +0x1f0, 0 or 1, selects the item table
    int m_choice1f4;            // +0x1f4, choice reported by the movie
    std::wstring m_text1f8[20]; // +0x1f8
    int m_raise478;             // +0x478, vf09 raises UI slot 27 once
    int m_decided47c;           // +0x47c
};
static_assert(sizeof(PopupPauseScroll) == 0x480, "observed owning allocation");
}}}  // namespace XG::Game::Menu
