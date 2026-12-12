#pragma once
#include "Game/Menu/CSZenyWindow.h"
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/PhotoShop.h"
#include "Game/Menu/StpDialog.h"
#include <cstdint>

namespace XG {
namespace Drv { class IAction; }
namespace Game { namespace Menu {
class ZenySelect;

// Stamp picker of the photo decoration menu (STAMP_LIST.iggy): a grid of five
// columns and four visible rows. Locked stamps can be bought with Zeny or with
// the store currency. RTTI names Menu::OggyBaseSe as the only parent; own
// virtuals are ??_G, vf09 and vf11. The movie handles carry the movie's
// function names; the other method and member names are GUESSES.
class StampList : public OggyBaseSe {
public:
    StampList();                                  // 0x1407af800
    ~StampList() override;                        // inlined in ??_G 0x1407afac0
    void vf09(float elapsed) override;            // 0x1407aff00
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1407afbb0

    void Show(int visible);                       // 0x1407afc50
    int GetSelectedId();                          // 0x1407aff80, -1 = none
    void Select(int index);                       // 0x1407b0090

private:
    typedef void (StampList::*State)(float elapsed);
    enum { kColumns = 5, kVisibleRows = 4, kVisibleCount = kColumns * kVisibleRows, kActionCount = 8 };
    // Directions of MoveCursor.
    enum Direction { kLeft = 0, kRight = 1, kUp = 2, kDown = 3 };
    // Currency kinds shared with ZenySelect and CSZenyWindow.
    enum Currency { kNoCurrency = -1, kZeny = 1, kStoreCurrency = 2 };

    void BindPad(int pad);             // 0x1407affc0
    int ScrollRow(int down);           // 0x1407b0180, nonzero when it wrapped
    void UpdateStamps();               // 0x1407b0240
    void ShowMessage(int message);     // 0x1407b04b0
    int MoveCursor(int direction);     // 0x1407b0d00

    void StateZenyPurchase(float elapsed);   // 0x1407b05d0
    void StateStorePurchase(float elapsed);  // 0x1407b0880
    void StateLoad(float elapsed);           // 0x1407b0e40
    void StateMain(float elapsed);           // 0x1407b13d0
    void StateSyncStore(float elapsed);      // 0x1407b1a50
    void StateMessage(float elapsed);        // 0x1407b1bb0
    void StateStoreMessage(float elapsed);   // 0x1407b1c30

    // No out-of-line copies exist.
    int GetLastScroll() const;
    int GetIndex() const { return m_scroll * kColumns + m_cursor; }

    std::uintptr_t m_init_online_setting;   // +0x1f0
    std::uintptr_t m_init_scroll_bar;       // +0x1f8
    std::uintptr_t m_move_scroll_bar;       // +0x200
    std::uintptr_t m_set_matrix_texture;    // +0x208
    std::uintptr_t m_put_matrix_texture;    // +0x210
    std::uintptr_t m_remove_matrix_texture; // +0x218
    std::uintptr_t m_unlock_stamp;          // +0x220
    std::uintptr_t m_cursor_visible;        // +0x228
    std::uintptr_t m_cursor_move;           // +0x230
    std::uintptr_t m_start;                 // +0x238
    std::uintptr_t m_end;                   // +0x240
    std::uintptr_t m_set_stamp_num;         // +0x248
    State m_state;                          // +0x250
    Drv::IAction* m_actions[kActionCount];  // +0x260
    int m_pad;                              // +0x2a0, user whose pad is bound
    int m_cursor;                           // +0x2a4, position on the visible page
    int m_scroll;                           // +0x2a8, first visible row
    unsigned int m_count;                   // +0x2ac
    int m_decided;                          // +0x2b0
    int m_cancelled;                        // +0x2b4
    PhotoShop* m_shop;                      // +0x2b8
    CSZenyWindow* m_zeny;                   // +0x2c0
    ZenySelect* m_select;                   // +0x2c8
    int m_currency;                         // +0x2d0, Currency picked in m_select
    StpDialog* m_dialog;                    // +0x2d8
    int m_store_busy;                       // +0x2e0
    int m_online;                           // +0x2e4
};
}}}  // namespace XG::Game::Menu
