#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// External menu cleanup run before OggyBaseSe destruction (also declared in
// TitleCmn.h).
void sub_14066dbd0(OggyBase* self);

// Training level/progress gauge (CMN_SYUREN.iggy) created by the record
// menus (0x14059d11c, RecordMaster 0x1405bfb1d; 0x200 bytes). RTTI names
// Menu::OggyBaseSe as the only parent. Own slots: 0 (??_G) and 9 (vf09);
// slot 11 is folded (0x140196d00) and the UI slot 3 helper 0x14060dbb0 is
// ICF-shared and stays external. GUESS: method and member names.
class TrainingGauge : public OggyBaseSe {
public:
    explicit TrainingGauge(int kind);         // 0x14060daa0
    ~TrainingGauge() override {               // inlined in ??_G 0x14060db60
        sub_14066dbd0(this);
    }
    void vf09(float elapsed) override;        // 0x14060dca0
    void vf11(Eva::EmDrawContext* ctx) override { OggyBase::vf11(ctx); }

    // Shows the gauge kind, the level and the progress (percent) of
    // `experience` towards the next level threshold.
    void SetLevel(int level, int experience);  // 0x14060dbc0
    void sub_14060dbb0();                      // sets UI slot 3, folded

public:
    int m_kind1f0;                            // +0x1f0, UI slot 0
    unsigned char m_unknown1f4[0x0c];
};
static_assert(sizeof(TrainingGauge) == 0x200, "observed owning allocation");
}}}  // namespace XG::Game::Menu
