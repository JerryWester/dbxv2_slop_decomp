#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/Result.h"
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
// Pointer-triple container whose cleanup belongs to ~HudResultState.
struct HudResultSeq {
    HudResultSeq() : m_begin(nullptr), m_end(nullptr), m_cap(nullptr) {}
    void* m_begin;
    void* m_end;
    void* m_cap;
};
struct HudResultState {
    // Inline in the owner's constructor (0x14088e2e0). The owner's EH map keeps
    // the Reset call in the pre-member state, so Reset is a non-throwing call.
    HudResultState() { Reset(); }
    ~HudResultState();
    void Reset() noexcept;                     // sub_1402314d0
    unsigned char unknown00[0x70];
    HudResultSeq seq70;
    HudResultSeq seq88;
    std::vector<HudResultEntry0c> pages;       // +0x0a0 (owner +0x2c0), 12-byte entries
    HudResultSeq seqb8;
    std::vector<HudResultEntry14> rewards;     // +0x0d0 (owner +0x2f0), 20-byte entries
    HudResultSeq seqe8;
    HudResultSeq seq100;
    HudResultSeq seq118;
    HudResultSeq seq130;
    HudResultSeq seq148;
    HudResultSeq seq160;
    HudResultSeq seq178;
    HudResultSeq seq190;
};
struct HudResultSummary {
    HudResultSummary();  // sub_14088e270: both texts L"", value 0
    std::wstring text00;
    std::wstring text20;
    int value40;
};
static_assert(sizeof(HudResultState) == 0x1a8, "required state extent");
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

// Children created by the constructor; RTTI gives their primary bases and the
// allocation sizes their extents. They are stored through HudResultOwned.
}  // namespace Battle
namespace Menu {
class TtlMenuCommonTitle : public OggyBase {
public:
    TtlMenuCommonTitle();  // sub_1408a6e80
    ~TtlMenuCommonTitle() override;
private:
    unsigned char m_unknown1d8[0x08];
};
class ResultPopup : public OggyBaseSe {
public:
    ResultPopup();  // sub_1405ce960
    ~ResultPopup() override;
private:
    unsigned char m_unknown1f0[0x20];
};
class PopupGetItem : public OggyBaseSe {
public:
    PopupGetItem();  // sub_1406755d0
    ~PopupGetItem() override;
private:
    unsigned char m_unknown1f0[0x20];
};
static_assert(sizeof(TtlMenuCommonTitle) == 0x1e0, "observed title allocation");
static_assert(sizeof(ResultPopup) == 0x210, "observed popup allocation");
static_assert(sizeof(PopupGetItem) == 0x210, "observed item popup allocation");
}  // namespace Menu
namespace Battle {
class TtlBtlHudLevelUp : public Menu::OggyBaseSe {
public:
    TtlBtlHudLevelUp();  // sub_1408805a0
    ~TtlBtlHudLevelUp() override;
private:
    unsigned char m_unknown1f0[0x10];
};
static_assert(sizeof(TtlBtlHudLevelUp) == 0x200, "observed level-up allocation");

// Lifetime/layout view, with update/event/draw code external.
// The source prefix does not certify full allocation size or original alignment.
class TtlBtlHudResult : public Menu::OggyBaseSe {
public:
    TtlBtlHudResult(void* owner, void* context);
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
    Menu::ResultSlot60 m_rows3c8[20];
    HudResultSummary m_summaryb48;
    HudResultSummary m_summaryb90;
    unsigned int m_framesbd8;  // dialog wait in frames
    int m_unknownbdc;
    void* m_unknownbe0;
    HudResultOwned* m_childbe8;
    HudResultOwned* m_childbf0;
    HudResultOwned* m_childbf8;
    HudResultOwned* m_childc00;
    HudResultOwned* m_childc08;
    HudResultOwned* m_childc10;
    HudResultOwned* m_childc18;
    HudResultOwned* m_childc20;
    HudResultOwned* m_childc28;
    void* m_ownerc30;          // constructor arguments
    void* m_contextc38;
};
}}}  // namespace XG::Game::Battle
