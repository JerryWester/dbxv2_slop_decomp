#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Top screen of the digital art book (ARTBOOK_TOP.iggy) with the illustration
// and movie buttons. RTTI names Menu::OggyBaseSe as the only parent;
// DArtBookMenu allocates 0x200 bytes. Own virtuals are ??_G, vf09, vf13 and
// vf17. Method and member names are GUESSES.
class DArtBookMainUI : public OggyBaseSe {
public:
    explicit DArtBookMainUI(int selected);             // 0x1404c39a0
    // Defined here: the only retail copy is inlined in ??_G 0x1404c3a70.
    ~DArtBookMainUI() override { vf04(); }
    void vf09(float elapsed) override;                 // 0x1404c3b90
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix* event) override;  // 0x1404c3ac0
    void vf17(const OggyEventPrefix* event) override;  // 0x1404c3af0

    int GetSelected() const;                           // 0x1404c3b10
    void SetValue66D850(int value);                    // 0x1404c3b20
    void SetSlot3(int value);                          // 0x1404c3b30
    void SetSlots4And5(int slot4, int slot5);          // 0x1404c3b40
    void ClearFlag4();                                 // 0x1404c3b80

private:
    int m_selected1f0;  // button reported by the movie, written back to slot 0
    unsigned char m_unknown1f4[0x0c];
};
static_assert(sizeof(DArtBookMainUI) == 0x200, "observed DArtBookMainUI allocation");
}}}  // namespace XG::Game::Menu
