#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Scrolling grid of the art book for pictures and movies: three rows of four
// are visible, and every filter keeps its own cursor. RTTI names
// Single<DArtImageList> and OggyBaseSe as the parents. GUESS: method and member
// names; the functions of the movie have theirs.
class DArtImageList : public Common::Procedure::Single<DArtImageList>, public OggyBaseSe {
public:
    enum { kColumnCount = 4, kRowCount = 3, kImageCount = kColumnCount * kRowCount };
    enum Command { kCommandLeft, kCommandRight, kCommandUp, kCommandDown, kCommandPageUp, kCommandPageDown };

    struct Cursor {
        Cursor() : cursor(0), top_row(0) {}

        int cursor;  // 0..11 in the visible part
        int top_row;
    };

    // Owned by the caller, so the positions outlive the list.
    struct State {
        std::vector<Cursor> cursors;  // one per filter
        int filter;
    };

    // One picture of the visible part. GUESS: names.
    struct Image {
        int number;
        wchar_t texture[0x40];  // name for imageListSetupMatrixTexture
        int value84;            // 0x84..0x8c: passed to imageListUpdateMatrixItem
        int value88;
        int value8c;
        int is_number_visible;
    };

    explicit DArtImageList(State* state);     // 0x1404c21c0
    ~DArtImageList() override;                // 0x1404c2450, ??_G 0x1404c2530
    int vf07() override;                      // 0x1404c28c0
    void vf09(float elapsed) override;        // 0x1404c3590
    void vf11(Eva::EmDrawContext* context) override;  // 0x1404c2740

    void AddFilterText(const wchar_t* text);  // 0x1404c25d0
    void End();                               // 0x1404c2780
    int GetCursor() const;                    // 0x1404c2800
    int GetTopRow() const;                    // 0x1404c2820
    int GetIndex() const;                     // 0x1404c2840
    int GetFilter() const;                    // 0x1404c2860
    int IsEndComp();                          // 0x1404c2870
    int IsWait();                             // 0x1404c2900
    void Move(int command, int count, int with_sound);  // 0x1404c2950
    int MoveToNextFilter();                   // 0x1404c2cb0, -1 without a movie
    int MoveToPrevFilter();                   // 0x1404c2d10, -1 without a movie
    void ResetCursors();                      // 0x1404c3250
    void ResetCursor();                       // 0x1404c3300
    void SetCursorVisible(int visible);       // 0x1404c33b0
    void SetFavoriteVisible(int visible, int index);  // 0x1404c3400
    void SetSearchIconVisible(int visible);   // 0x1404c34b0
    void Open(int start);                     // 0x1404c3500
    // Shows images[0..11]; count is the number of pictures in the whole list.
    void SetImages(const Image* images, int count, int with_textures);  // 0x1404c3600
    void ClampTopRow(int count);              // 0x1404c3930

private:
    enum StateMask { kMaskStart = 1, kMaskRequested = 2, kMaskReady = 4 };

    Cursor& GetCurrent() const { return m_state2e0->cursors[m_state2e0->filter]; }
    static int GetLastTopRow(int count);
    void SetMovieFlag(std::uintptr_t member, int value);
    void SetMovieNumber(std::uintptr_t member, double value);
    void SetFilter(int filter);
    int MoveCursor(int command, int count);   // 0x1404c2a20
    void SendCursor();                        // 0x1404c3320
    void StateLoad();                         // 0x1404c2d70
    void StateWait();                         // 0x1404c3210

    // Functions of the movie.
    std::uintptr_t m_is_initialized240;
    std::uintptr_t m_start248;
    std::uintptr_t m_is_wait250;
    std::uintptr_t m_end258;
    std::uintptr_t m_is_end_comp260;
    std::uintptr_t m_init_scroll_bar268;
    std::uintptr_t m_move_scroll_bar270;
    std::uintptr_t m_cursor_visible278;
    std::uintptr_t m_cursor_move280;
    std::uintptr_t m_setup_matrix_texture288;
    std::uintptr_t m_update_matrix_item290;
    std::uintptr_t m_reset_matrix_item298;
    std::uintptr_t m_add_filter_text2a0;
    std::uintptr_t m_move_to_next_filter2a8;
    std::uintptr_t m_move_to_prev_filter2b0;
    std::uintptr_t m_move_to_selected_filter2b8;
    std::uintptr_t m_set_image_number_visible2c0;
    std::uintptr_t m_set_favorite_visible2c8;
    std::uintptr_t m_set_new_icon_invisible2d0;
    std::uintptr_t m_set_search_icon_visible2d8;
    State* m_state2e0;
    int m_icon2e8;  // state of the button icons
};
static_assert(sizeof(DArtImageList::State) == 0x20, "filter at 0x18");
static_assert(sizeof(DArtImageList::Image) == 0x94, "stride in SetImages");
static_assert(sizeof(DArtImageList) == 0x2f0, "end of the members");
}}}  // namespace XG::Game::Menu
