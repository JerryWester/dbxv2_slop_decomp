#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>

namespace XG { namespace Game { namespace Battle {
// GUESS: view names. State cleanup visits thirteen24-byte container fields at
// +0x70..+0x1a7; their element types and the preceding state remain opaque.
// Keep the actual out-of-line cleanup boundary; its implementation is external.
struct HudResultState {
    ~HudResultState();
    unsigned char unknown00[0x1a8];
};
struct HudResultTextRow {
    ~HudResultTextRow();  // External cleanup of the three observed strings.
    std::wstring text00;
    std::wstring text20;
    std::wstring text40;
};
struct HudResultSummary {
    std::wstring text00;
    std::wstring text20;
    int value40;
};
static_assert(sizeof(HudResultState) == 0x1a8, "required state extent");
static_assert(sizeof(HudResultTextRow) == 0x60, "observed row stride");
static_assert(sizeof(HudResultSummary) == 0x48, "observed summary stride");

// Primary virtual-deletion interface view. Only actual slot0 is represented;
// concrete child classes and their remaining interfaces are not recovered.
class HudResultOwned {
public:
    virtual ~HudResultOwned();
};

// Lifetime/layout view, with constructor and update/event/draw code external.
// The source prefix does not certify full allocation size or original alignment.
class TtlBtlHudResult : public Menu::OggyBaseSe {
public:
    ~TtlBtlHudResult() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* context) override;
    void vf17(const Menu::OggyEventPrefix* event) override;
private:
    unsigned char m_unknown1f0[0x30];
    HudResultState m_state220;
    HudResultTextRow m_rows3c8[20];
    HudResultSummary m_summaryb48;
    HudResultSummary m_summaryb90;
    unsigned char m_unknownbd8[0x10];
    HudResultOwned* m_childbe8;
    HudResultOwned* m_childbf0;
    HudResultOwned* m_childbf8;
    HudResultOwned* m_childc00;
    HudResultOwned* m_childc08;
    HudResultOwned* m_childc10;
    HudResultOwned* m_childc18;
    HudResultOwned* m_childc20;
    HudResultOwned* m_childc28;
    unsigned char m_unknownc30[0x10];  // Constructor copies two incoming words.
};
}}}  // namespace XG::Game::Battle
