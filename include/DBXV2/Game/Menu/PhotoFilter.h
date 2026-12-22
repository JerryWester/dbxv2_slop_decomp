#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "PostFx/PostFxState.h"
#include <cstdint>

namespace XG {
namespace Drv { class IAction; }
namespace Game { namespace Menu {
class PhotoButton;

// Filter menu of the photo mode: a preset line and eight parameter lines that
// are written to the post effect state of the screen. RTTI names OggyBaseSe as
// the only parent. The movie handles carry the movie's function names; the
// other method, member and enumerator names are GUESSES.
class PhotoFilter : public OggyBaseSe {
public:
    PhotoFilter();                                  // 0x1407ab6c0
    ~PhotoFilter() override;                        // inlined in ??_G 0x1407ab9d0
    void vf09(float elapsed) override;              // 0x1407ac050
    void vf11(Eva::EmDrawContext* ctx) override;    // 0x1407aba90
    void vf17(const OggyEventPrefix* event) override {}

    void Show(int visible);                         // 0x1407abf90
    void Reset();                                   // 0x1407ac0d0
    void UpdateButton(float elapsed);               // 0x1407ac2d0
    void Refresh();                                 // 0x1407ac360
    void Restore();                                 // 0x1407ac380

private:
    enum { kPresetLine = 0, kParamCount = 8, kLineCount = 9, kActionCount = 6 };
    enum Param {
        kParam0 = 0,
        kParam1 = 1,
        kParamBrightness = 2,  // scales the color
        kParam3 = 3,
        kParamDepth = 4,       // near range of the depth factor
        kParam5 = 5,
        kParam6 = 6,
        kParam7 = 7,
    };

    static int IsSameState(const PostFx::PostFxState_Yebis& a, const PostFx::PostFxState_Yebis& b);  // 0x1407abae0
    void BindPad(int pad);                          // 0x1407ac200
    void MoveLineCursor();                          // 0x1407ac310
    void ReadState(const PostFx::PostFxState_Yebis& state);  // 0x1407ac3d0
    void ApplyParams();                             // 0x1407ac5d0
    void LoadPreset(int preset);                    // 0x1407aca30
    void UpdatePresetName(int is_changed);          // 0x1407acbb0
    void UpdateInput();                             // 0x1407ace90
    void UpdateParams();                            // 0x1407ad210
    void StateLoad(float elapsed);                  // 0x1407ad3c0
    void StateMain(float elapsed);                  // 0x1407ad700

    void RestoreState();
    void SendParam(unsigned int index);

    std::uintptr_t m_window_start1f0;
    std::uintptr_t m_window_end1f8;
    std::uintptr_t m_set_preset_name200;
    std::uintptr_t m_animate_preset_arrow_l208;
    std::uintptr_t m_animate_preset_arrow_r210;
    std::uintptr_t m_move_line_cursor218;
    std::uintptr_t m_set_filter_param220;
    std::uintptr_t m_set_filter_item_name228;
    int m_line230;
    int m_preset234;             // 0 = the state of the screen
    float m_params238[kParamCount];  // 0..100
    int m_is_changed258;         // a parameter differs from the preset
    int m_unknown25c;
    int m_is_applied260;         // the screen shows a filter
    Drv::IAction* m_actions268[kActionCount];
    int m_pad298;
    PostFx::PostFxState_Yebis m_original2a0;
    PostFx::PostFxState_Yebis m_current410;
    void (PhotoFilter::*m_state580)(float elapsed);
    PhotoButton* m_button590;
};
}}}  // namespace XG::Game::Menu
