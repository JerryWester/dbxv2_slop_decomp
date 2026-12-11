#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
// Store title bar (STORETITLE.iggy). RTTI names Menu::OggyBaseSe as the only
// parent; the store owner (sub_1405f0cb0) allocates 0x230 bytes and constructs
// it with its mode. GUESS: method and member names.
class StoreTitle : public OggyBaseSe {
public:
    explicit StoreTitle(int mode);  // 0x1405f1f50
    ~StoreTitle() override {        // inlined in ??_G 0x1405f2040
        vf04();
    }
    // Slots 9 and 11 are ICF-shared bodies 'if (m_ui40) Menu::OggyBase::vfNN'
    // (0x140462c80 and 0x140462950).
    void vf09(float elapsed) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf09(elapsed);
        }
    }
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }

    void Open();     // 0x1405f2090
    void Close();    // 0x1405f2150
    int IsEnded();   // 0x1405f21a0
    void Start();    // 0x1405f2260

private:
    // ICF-shared body 0x1404da050 (same layout in other menus).
    void SetText(int member, const wchar_t* text);

public:
    // UI member handles looked up by Open: MenuStart, MenuEnd, SetSubTitle,
    // ChangeSubTitle, IsEnded, SetMedalType.
    std::uintptr_t m_members1f0[6];
    int m_mode220;  // +0x220, 2 selects the HED_STP subtitle
    unsigned char m_unknown224[0x0c];
};
static_assert(sizeof(StoreTitle) == 0x230, "observed owning allocation");
}}}  // namespace XG::Game::Menu
