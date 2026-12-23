#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
// Large picture of the gallery and loading screen menus, with a number and a
// price below it. RTTI names Single<ImageFull> and OggyBaseSe as the parents.
// GUESS: method and member names; the functions of the movie have theirs.
class ImageFull : public Common::Procedure::Single<ImageFull>, public OggyBaseSe {
public:
    ImageFull();                        // 0x1405380d0
    ~ImageFull() override;              // 0x140538390, ??_G 0x140538430
    void vf09(float elapsed) override;  // 0x1405389b0
    void vf11(Eva::EmDrawContext* context) override;  // folded with 0x1404c2740

    void End();                         // 0x1405384a0
    int IsEndComp();                    // 0x140538520
    int IsPushInWait();                 // 0x140538570
    int IsPushOutWait();                // 0x1405385c0
    int IsWait();                       // 0x140538610
    void SetCheckVisible(int visible);  // 0x140538660
    void SetColorFilter(int enable);    // 0x1405386b0
    void SetFavorite(int favorite);     // 0x140538700
    void SetImageVisible(int visible);  // 0x140538750
    void SetMode(int mode);             // 0x1405387a0
    void SetNumberVisible(int visible);  // 0x1405387f0
    void sub_140538840(int visible);    // shows the price, not written
    void Open(int start);               // 0x1405388a0
    void StartPushIn();                 // 0x140538930
    void StartPushOut();                // 0x140538970
    using OggyBaseSe::SetStateMask;     // the viewer of the art book clears bit 1

private:
    enum StateMask { kMaskStart = 1, kMaskMode = 2 };

    void CallMovie(std::uintptr_t member);
    int AskMovie(std::uintptr_t member);
    void SetMovieFlag(std::uintptr_t member, int value);
    void SendMode(int mode);  // 0x140538bb0
    void StateLoad();         // 0x140538c40
    void StateStart();        // 0x140538f20

    // Functions of the movie.
    std::uintptr_t m_start240;
    std::uintptr_t m_is_wait248;
    std::uintptr_t m_end250;
    std::uintptr_t m_is_end_comp258;
    std::uintptr_t m_start_push_out260;
    std::uintptr_t m_is_push_out_wait268;
    std::uintptr_t m_start_push_in270;
    std::uintptr_t m_is_push_in_wait278;
    std::uintptr_t m_set_mode280;
    std::uintptr_t m_set_load_illust288;
    std::uintptr_t m_set_number290;
    std::uintptr_t m_set_number_text298;
    std::uintptr_t m_set_number_visible2a0;
    std::uintptr_t m_set_price2a8;
    std::uintptr_t m_set_price_visible2b0;
    std::uintptr_t m_set_check_visible2b8;
    std::uintptr_t m_set_color_filter2c0;
    std::uintptr_t m_set_favorite2c8;
    std::uintptr_t m_set_image_visible2d0;
    int m_mode2d8;
};
static_assert(sizeof(ImageFull) == 0x2e0, "observed member extent");
}}}  // namespace XG::Game::Menu
