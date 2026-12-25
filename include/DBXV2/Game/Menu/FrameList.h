#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG {
namespace Drv { class IAction; }
namespace Game { namespace Menu {
class CSZenyWindow;
class PhotoShop;
class StpDialog;
class ZenySelect;

// List of the photo frames in the photo decoration menu (FRAME_LIST.iggy): two columns and
// three visible rows. Sister class of StampList with the same members. RTTI names
// Menu::OggyBaseSe as the only parent. Partial: the constructor and the members that read the
// unlock state of the frames, buy them or read the input are only declared. GUESS: all names.
class FrameList : public OggyBaseSe {
public:
    FrameList();                                  // 0x1407a0d40, not part of this unit
    ~FrameList() override;                        // ??_G 0x1407a0ff0, not part of this unit
    void vf09(float elapsed) override;            // 0x1407a1490, not part of this unit
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1407a10e0, not part of this unit

    int IsDialogOpen();                           // 0x1407a1180, the same function as in StampList
    int GetSelectedId();                          // 0x1407a1510, -1: none
    void Select(int index);                       // 0x1407a1670

private:
    typedef void (FrameList::*State)(float elapsed);
    enum { kColumns = 2, kVisibleRows = 3, kVisibleCount = kColumns * kVisibleRows, kActionCount = 8 };
    enum Direction { kLeft = 0, kRight = 1, kUp = 2, kDown = 3 };  // of MoveCursor

    void InitScrollBar(unsigned int count);       // 0x1407a1550
    void BindPad(int pad);                        // 0x1407a15a0
    void SendCursor();                            // 0x1407a1740, the same function as in StampList
    void UpdateFrames();                          // 0x1407a1790, not part of this unit
    int ScrollRow(int down);                      // 0x1407a19d0, nonzero when it wrapped
    int MoveCursor(int direction);                // 0x1407a22e0
    void StateSyncStore(float elapsed);           // 0x1407a2fe0, not part of this unit
    void StateStoreMessage(float elapsed);        // 0x1407a31d0

    // No out-of-line copies exist.
    int GetLastScroll() const;
    int GetIndex() const { return m_scroll2a8 * kColumns + m_cursor2a4; }

    // The functions of the movie, as in StampList.
    std::uintptr_t m_init_online_setting1f0;
    std::uintptr_t m_init_scroll_bar1f8;
    std::uintptr_t m_move_scroll_bar200;
    std::uintptr_t m_functions208[5];
    std::uintptr_t m_cursor_move230;
    std::uintptr_t m_functions238[3];
    State m_state250;
    Drv::IAction* m_actions260[kActionCount];
    int m_pad2a0;                                 // user whose pad is bound
    int m_cursor2a4;                              // position on the visible page
    int m_scroll2a8;                              // first visible row
    unsigned int m_count2ac;
    int m_decided2b0;
    int m_cancelled2b4;
    PhotoShop* m_shop2b8;
    CSZenyWindow* m_zeny2c0;
    ZenySelect* m_select2c8;
    int m_currency2d0;
    StpDialog* m_dialog2d8;
    int m_store_busy2e0;
    int m_online2e4;
};
}}}  // namespace XG::Game::Menu
