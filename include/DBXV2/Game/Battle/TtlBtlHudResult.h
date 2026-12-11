#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Battle {
// GUESS: view names. State cleanup visits thirteen24-byte container fields at
// +0x70..+0x1a7; their element types and the preceding state remain opaque.
// Keep the actual out-of-line cleanup boundary; its implementation is external.
struct HudResultEntry0c {
    int id00;  // page id shown/sent to the page list
    unsigned char unknown04[8];
};
struct HudResultEntry14 {
    unsigned char unknown00[0x14];
};
struct HudResultState {
    ~HudResultState();
    unsigned char unknown00[0xa0];
    std::vector<HudResultEntry0c> pages;       // +0x0a0 (owner +0x2c0), 12-byte entries
    unsigned char unknownb8[0x18];
    std::vector<HudResultEntry14> rewards;     // +0x0d0 (owner +0x2f0), 20-byte entries
    unsigned char unknowne8[0xc0];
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
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    virtual void vf04();
    virtual void vf05();
    virtual void vf06();
    virtual int vf07();  // ready
    virtual void vf08();
    virtual void vf09(float elapsed);
    virtual void vf10();
    virtual void vf11(Eva::EmDrawContext* context);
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
    float m_time1f0;         // accumulated frame time
    int m_kind1f4;           // result kind, selects the setup helper
    int m_mode1f8;           // set to 2 by the "close" event
    int m_page1fc;           // current page
    int m_previous_page200;
    int m_row204;            // event 3 row
    int m_result208;         // < 0 skips the result dialog
    int m_flag20c;           // event 4 (skip/advance)
    int m_flag210;
    int m_pending214;        // clears sound flag 0x800 on close
    int m_pending218;
    unsigned char m_unknown21c[4];
    HudResultState m_state220;
    HudResultTextRow m_rows3c8[20];
    HudResultSummary m_summaryb48;
    HudResultSummary m_summaryb90;
    unsigned int m_framesbd8;  // dialog wait in frames
    unsigned char m_unknownbdc[0x0c];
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
