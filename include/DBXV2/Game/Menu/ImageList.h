#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { namespace Game { namespace Menu {
// Scrolling grid of gallery pictures: three rows of four are visible. RTTI
// names Single<ImageList> and OggyBaseSe as the parents. GUESS: method and
// member names; the functions of the movie have theirs.
class ImageList : public Common::Procedure::Single<ImageList>, public OggyBaseSe {
public:
    enum { kColumnCount = 4, kRowCount = 3, kImageCount = kColumnCount * kRowCount };
    enum Command { kCommandLeft, kCommandRight, kCommandUp, kCommandDown, kCommandPrevious, kCommandNext };

    // One picture of the visible part. GUESS: names.
    struct Image {
        int number;             // see Common::LoadIllustManager
        unsigned int value04;   // passed to imageListUpdateMatrixItem
        int value08;            // passed to imageListUpdateMatrixItem
        wchar_t texture[0x40];  // name for imageListSetupMatrixTexture
    };

    ImageList();                        // 0x140538fc0
    ~ImageList() override;              // 0x140539250, ??_G 0x140539330
    int vf07() override;                // folded, 0x1404c28c0
    void vf09(float elapsed) override;  // 0x1405398a0
    void vf11(Eva::EmDrawContext* context) override;  // folded, 0x1404c2740

    void AddFilterText(const wchar_t* text);  // 0x1405393d0
    void End();                               // 0x1405394b0
    int GetTopRow() const;                    // 0x140539530
    int GetIndex() const;                     // 0x140539540
    int IsEndComp();                          // 0x140539550
    int IsWait();                             // 0x1405395a0
    int PushL1();                             // 0x1405395f0, -1 without a movie
    int PushR1();                             // 0x140539640, -1 without a movie
    void SetCheckVisible(int visible, int index);  // 0x140539690
    void SetCursorVisible(int visible);       // 0x1405396f0
    void SetFilterText(int index);            // 0x140539750
    void SetCursor(int cursor, int top_row);  // 0x1405397b0
    void Open(int start, int mode);           // 0x140539810
    void Move(int command, int count);        // 0x140539910
    // Shows images[0..11]; count is the number of pictures in the whole list.
    void SetImages(const Image* images, int count, int with_textures);  // 0x1405399f0

private:
    enum StateMask { kMaskStart = 1, kMaskRequested = 2, kMaskReady = 4 };

    void CallMovie(std::uintptr_t member);
    void SetMovieNumber(std::uintptr_t member, double value);
    static int GetLastTopRow(int count);
    void SendCursor();                        // 0x140539d50
    int MoveCursor(int command, int count);   // 0x140539db0
    void StateLoad();                         // 0x14053a070
    void StateWait();                         // folded, 0x1404c3210

    // Functions of the movie.
    std::uintptr_t m_is_initialized240;
    std::uintptr_t m_init_scroll_bar248;
    std::uintptr_t m_move_scroll_bar250;
    std::uintptr_t m_setup_matrix_texture258;
    std::uintptr_t m_update_matrix_item260;
    std::uintptr_t m_put_matrix_texture268;
    std::uintptr_t m_remove_matrix_texture270;
    std::uintptr_t m_unlock_image278;  // not called by this class
    std::uintptr_t m_cursor_visible280;
    std::uintptr_t m_cursor_move288;
    std::uintptr_t m_start290;
    std::uintptr_t m_is_wait298;
    std::uintptr_t m_end2a0;
    std::uintptr_t m_is_end_comp2a8;
    std::uintptr_t m_set_image_num2b0;
    std::uintptr_t m_push_l1_2b8;
    std::uintptr_t m_push_r1_2c0;
    std::uintptr_t m_add_filter_text2c8;
    std::uintptr_t m_set_filter_text2d0;
    std::uintptr_t m_set_check_visible2d8;
    int m_cursor2e0;   // 0..11 in the visible part
    int m_top_row2e4;
    int m_mode2e8;     // argument of imageListStart
    int m_icon2ec;     // state of the button icons
};
static_assert(sizeof(ImageList::Image) == 0x8c, "stride in SetImages");
static_assert(sizeof(ImageList) == 0x2f0, "end of the members");
}}}  // namespace XG::Game::Menu
