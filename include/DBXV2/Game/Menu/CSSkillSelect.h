#pragma once
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/CmnGuideWindow.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {

// Popup with three choices and a help text (POPUP_SKILLSEL.iggy), used by the
// character editor and in the lobby. RTTI names OggyBaseSe as the only parent;
// vtable 0x1410af960. GUESS: method, member and enum names.
class CSSkillSelect : public OggyBaseSe {
public:
    enum Mode { kModeEdit = 0, kModeLobby = 1 };

    CSSkillSelect(int mode, int selected);            // 0x140509360
    ~CSSkillSelect() override;                        // inlined in ??_G 0x1405095d0
    void vf04() override;                             // 0x1405098d0
    void vf09(float elapsed) override;                // 0x140509de0
    void vf11(Eva::EmDrawContext* context) override;  // 0x140509860
    void vf13(const OggyEventPrefix*) override;       // 0x140509660, closes it

    void SetHelpText(const wchar_t* text);  // 0x1405096a0, null: the text of the choice
    void Open();                            // 0x1405098b0
    void GetSelected(int* selected);        // 0x140509930
    int IsReady();                          // 0x140509940
    void Reset();                           // 0x140509950, only after it is closed
    void SetOpenAtOnce(int is_enabled);     // 0x140509dd0

private:
    enum State {
        kStateLoad = 0,
        kStateReady = 1,
        kStateOpen = 2,
        kStateShown = 3,
        kStateClose = 4,
        kStateClosed = 5,
    };

    int m_open_at_once1f0;
    int m_mode1f4;
    int m_state1f8;
    int m_first_selected1fc;
    int m_selected200;
    CmnGuideWindow* m_help208;
    ButtonGuide* m_guide210;  // only in kModeEdit
};
static_assert(sizeof(CSSkillSelect) == 0x220, "end of the members, aligned");
}}}  // namespace XG::Game::Menu
