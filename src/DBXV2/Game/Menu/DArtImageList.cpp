#include "XG/Heap.h"
#include "Game/Menu/DArtImageList.h"
#include "XG/OggyManager.h"
#include <algorithm>
#include <cwchar>
#include <string>

// Some SDK header defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
extern const char* g_dart_image_list_files_1414ba750[2];  // movie and textures

void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
int sub_14066d5d0(OggyBase* self);
// Refresh the button icons of a movie after a change of the controller.
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);

typedef Common::OggyUiNumberPrefix Argument;

DArtImageList::DArtImageList(State* state)
    : OggyBaseSe(2, 0), m_is_initialized240(0), m_start248(0), m_is_wait250(0), m_end258(0), m_is_end_comp260(0),
      m_init_scroll_bar268(0), m_move_scroll_bar270(0), m_cursor_visible278(0), m_cursor_move280(0),
      m_setup_matrix_texture288(0), m_update_matrix_item290(0), m_reset_matrix_item298(0), m_add_filter_text2a0(0),
      m_move_to_next_filter2a8(0), m_move_to_prev_filter2b0(0), m_move_to_selected_filter2b8(0),
      m_set_image_number_visible2c0(0), m_set_favorite_visible2c8(0), m_set_new_icon_invisible2d0(0),
      m_set_search_icon_visible2d8(0), m_state2e0(state) {
    for (int i = 0; i < 2; ++i) {
        const std::string file = g_dart_image_list_files_1414ba750[i];
        SetSourceCharacterFile(i, file.c_str(), 1, 1);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    SetState(&DArtImageList::StateLoad);
    m_icon2e8 = -1;
}

inline DArtImageList::~DArtImageList() { sub_140790710()->GetTextureSet(19)->SetCount(0); }

void DArtImageList::AddFilterText(const wchar_t* text) {
    if (!m_ui40) return;
    wchar_t buffer[0x20] = {};
    sub_1402ab5d0(buffer, 0x20, text);
    Argument argument;
    argument.type = 6;
    argument.wide_string = buffer;
    argument.length = static_cast<int>(std::wcslen(buffer));
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_add_filter_text2a0, &result, 1, &argument);
    const unsigned int count = static_cast<unsigned int>(result.number);
    while (m_state2e0->cursors.size() < count) m_state2e0->cursors.push_back(Cursor());
}

void DArtImageList::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended() || !HasStateMask(kMaskStart)) return;
    OggyBase::vf11(context);
}

void DArtImageList::End() {
    if (m_ui40) m_ui40->interface->set_member(m_ui40, m_end258, nullptr, 0, nullptr);
    SetState(nullptr);
}

int DArtImageList::GetCursor() const { return GetCurrent().cursor; }
int DArtImageList::GetTopRow() const { return GetCurrent().top_row; }
int DArtImageList::GetIndex() const { return GetCurrent().cursor + GetCurrent().top_row * kColumnCount; }
int DArtImageList::GetFilter() const { return m_state2e0->filter; }

int DArtImageList::IsEndComp() {
    if (!m_ui40) return 0;
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_is_end_comp260, &result, 0, nullptr);
    return result.word;
}

int DArtImageList::vf07() { return OggyBase::vf07() && HasStateMask(kMaskReady); }

int DArtImageList::IsWait() {
    if (!m_ui40) return 0;
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_is_wait250, &result, 0, nullptr);
    return result.word;
}

void DArtImageList::Move(int command, int count, int with_sound) {
    if (!m_ui40 || !sub_14066d5d0(this) || !count) return;
    const int old_cursor = GetCurrent().cursor;
    const int old_top_row = GetCurrent().top_row;
    MoveCursor(command, count);
    const int cursor = GetCurrent().cursor;
    const int top_row = GetCurrent().top_row;
    if (old_cursor != cursor) SendCursor();
    if (with_sound && (old_cursor != cursor || old_top_row != top_row)) PlayIndexedMenuSound(3);
}

inline int DArtImageList::GetLastTopRow(int count) {
    return std::max(0, count / kColumnCount + (count % kColumnCount != 0) - kRowCount);
}

int DArtImageList::MoveCursor(int command, int count) {
    if (count) {
        for (;;) {
            Cursor& current = GetCurrent();
            const int last_top_row = GetLastTopRow(count);
            switch (command) {
            case kCommandLeft:
                --current.cursor;
                break;
            case kCommandRight:
                ++current.cursor;
                break;
            case kCommandUp:
                current.cursor -= kColumnCount;
                break;
            case kCommandDown:
                current.cursor += kColumnCount;
                break;
            case kCommandPageUp:
                if (last_top_row > 0 && current.top_row > 0) {
                    current.top_row -= kRowCount;
                    if (current.top_row < 0) current.top_row = 0;
                } else if (current.cursor >= kColumnCount) {
                    current.cursor %= kColumnCount;
                }
                break;
            case kCommandPageDown: {
                int row;
                if (last_top_row > 0) {
                    if (current.top_row < last_top_row) {
                        current.top_row += kRowCount;
                        if (last_top_row < current.top_row) current.top_row = last_top_row;
                        break;
                    }
                    row = kRowCount - 1;
                } else {
                    row = (count - 1) / kColumnCount;
                }
                if (current.cursor < row * kColumnCount) {
                    current.top_row = last_top_row;
                    current.cursor = current.cursor % kColumnCount + row * kColumnCount;
                }
                break;
            }
            }
            const int visible_count =
                count <= kImageCount ? (count - 1) / kColumnCount * kColumnCount + kColumnCount : kImageCount;
            if (current.cursor < 0) {
                int is_wrapped = 0;
                if (last_top_row) {
                    Cursor& position = GetCurrent();
                    if (--position.top_row < 0) {
                        is_wrapped = 1;
                        position.top_row = last_top_row;
                    }
                } else {
                    is_wrapped = 1;
                }
                if (is_wrapped)
                    current.cursor += visible_count;
                else
                    current.cursor += kColumnCount;
            } else if (current.cursor > visible_count - 1) {
                int is_wrapped = 0;
                if (last_top_row) {
                    Cursor& position = GetCurrent();
                    ++position.top_row;
                    if (last_top_row < position.top_row) {
                        is_wrapped = 1;
                        position.top_row = 0;
                    }
                } else {
                    is_wrapped = 1;
                }
                if (is_wrapped)
                    current.cursor -= visible_count;
                else
                    current.cursor -= kColumnCount;
            }
            const int index = GetCurrent().top_row * kColumnCount + GetCurrent().cursor;
            if (index < count) break;
            if (count <= 0 || command == -1) {
                Cursor& moved = GetCurrent();
                moved.cursor = 0;
                moved.top_row = 0;
                SendCursor();
                break;
            }
            switch (command) {
            case kCommandLeft:
            case kCommandRight:
                continue;
            case kCommandUp:
            case kCommandDown:
            case kCommandPageUp:
            case kCommandPageDown: {
                // Into the gap of the last row: step back to its last picture.
                const int column = count % kColumnCount - count + index;
                if (column >= 0 && column < kColumnCount) {
                    command = kCommandLeft;
                    continue;
                }
                break;
            }
            }
            break;
        }
        return 1;
    }
    return 0;
}

int DArtImageList::MoveToNextFilter() {
    if (!m_ui40) return -1;
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_move_to_next_filter2a8, &result, 0, nullptr);
    return m_state2e0->filter = static_cast<int>(result.number);
}

int DArtImageList::MoveToPrevFilter() {
    if (!m_ui40) return -1;
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_move_to_prev_filter2b0, &result, 0, nullptr);
    return m_state2e0->filter = static_cast<int>(result.number);
}

inline void DArtImageList::SetMovieNumber(std::uintptr_t member, double value) {
    Argument argument;
    argument.type = 4;
    argument.number = value;
    m_ui40->interface->set_member(m_ui40, member, nullptr, 1, &argument);
}

inline void DArtImageList::SetFilter(int filter) {
    if (!m_ui40) return;
    SetMovieNumber(m_move_to_selected_filter2b8, filter);
    m_state2e0->filter = filter;
}

void DArtImageList::StateLoad() {
    if (!OggyBase::vf07()) return;
    if (!m_ui40 && !HasStateMask(kMaskRequested)) {
        SetStateMask(kMaskRequested, 1);
        OggyBase::vf08(1, -1, 19);
        sub_14066d890(this, 4, 0, 0);
        Argument mode;
        mode.type = 4;
        mode.number = 1.0;
        m_ui40->interface->set_member(m_ui40, m_ui40->interface->lookup(m_ui40, "setInitializeMode"), nullptr, 1, &mode);
        m_ui40->interface->set_member(m_ui40, m_ui40->interface->lookup(m_ui40, "imageListInitialize"), nullptr, 0,
                                      nullptr);
        m_is_initialized240 = m_ui40->interface->lookup(m_ui40, "isImageListInitialized");
    }
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_is_initialized240, &result, 0, nullptr);
    if (!result.word) return;
    m_start248 = m_ui40->interface->lookup(m_ui40, "imageListStart");
    m_is_wait250 = m_ui40->interface->lookup(m_ui40, "imageListIsWait");
    m_end258 = m_ui40->interface->lookup(m_ui40, "imageListEnd");
    m_is_end_comp260 = m_ui40->interface->lookup(m_ui40, "imageListIsEndComp");
    m_init_scroll_bar268 = m_ui40->interface->lookup(m_ui40, "imageListInitScrollBar");
    m_move_scroll_bar270 = m_ui40->interface->lookup(m_ui40, "imageListMoveScrollBar");
    m_cursor_visible278 = m_ui40->interface->lookup(m_ui40, "imageListCursorVisible");
    m_cursor_move280 = m_ui40->interface->lookup(m_ui40, "imageListCursorMove");
    m_setup_matrix_texture288 = m_ui40->interface->lookup(m_ui40, "imageListSetupMatrixTexture");
    m_update_matrix_item290 = m_ui40->interface->lookup(m_ui40, "imageListUpdateMatrixItem");
    m_reset_matrix_item298 = m_ui40->interface->lookup(m_ui40, "imageListResetMatrixItem");
    m_move_to_next_filter2a8 = m_ui40->interface->lookup(m_ui40, "imageListMoveToNextFilter");
    m_move_to_prev_filter2b0 = m_ui40->interface->lookup(m_ui40, "imageListMoveToPrevFilter");
    m_add_filter_text2a0 = m_ui40->interface->lookup(m_ui40, "imageListAddFilterText");
    m_move_to_selected_filter2b8 = m_ui40->interface->lookup(m_ui40, "imageListMoveToSelectedFilter");
    m_set_image_number_visible2c0 = m_ui40->interface->lookup(m_ui40, "imageListSetImageNumberVisible");
    m_set_favorite_visible2c8 = m_ui40->interface->lookup(m_ui40, "imageListSetFavoriteVisible");
    m_set_new_icon_invisible2d0 = m_ui40->interface->lookup(m_ui40, "imageListSetNewIconInvisible");
    m_set_search_icon_visible2d8 = m_ui40->interface->lookup(m_ui40, "imageListSetSearchIconVisible");
    if (HasStateMask(kMaskStart)) {
        m_ui40->interface->set_member(m_ui40, m_start248, nullptr, 0, nullptr);
        SetFilter(m_state2e0->filter);
        SendCursor();
    }
    SetStateMask(kMaskReady, 1);
    SetState(&DArtImageList::StateWait);
}

void DArtImageList::StateWait() {
    if (m_ui40 && !HasStateMask(kMaskStart)) Finish();
}

void DArtImageList::ResetCursors() {
    for (Cursor& cursor : m_state2e0->cursors) {
        cursor.cursor = 0;
        cursor.top_row = 0;
    }
    if (!m_ui40) return;
    Argument argument;
    argument.type = 4;
    argument.number = GetCurrent().cursor;
    m_ui40->interface->set_member(m_ui40, m_cursor_move280, nullptr, 1, &argument);
    m_ui40->interface->set_member(m_ui40, m_set_new_icon_invisible2d0, nullptr, 1, &argument);
}

void DArtImageList::ResetCursor() {
    Cursor& current = GetCurrent();
    current.cursor = 0;
    current.top_row = 0;
    SendCursor();
}

void DArtImageList::SendCursor() {
    if (!m_ui40) return;
    Argument argument;
    argument.type = 4;
    argument.number = GetCurrent().cursor;
    m_ui40->interface->set_member(m_ui40, m_cursor_move280, nullptr, 1, &argument);
    m_ui40->interface->set_member(m_ui40, m_set_new_icon_invisible2d0, nullptr, 1, &argument);
}

inline void DArtImageList::SetMovieFlag(std::uintptr_t member, int value) {
    if (!m_ui40) return;
    Argument argument;
    argument.type = 3;
    argument.word = value;
    m_ui40->interface->set_member(m_ui40, member, nullptr, 1, &argument);
}

void DArtImageList::SetCursorVisible(int visible) { SetMovieFlag(m_cursor_visible278, visible); }

void DArtImageList::SetFavoriteVisible(int visible, int index) {
    if (!m_ui40) return;
    Argument arguments[2];
    arguments[0].type = 3;
    arguments[0].word = visible;
    arguments[1].type = 4;
    arguments[1].number = index;
    m_ui40->interface->set_member(m_ui40, m_set_favorite_visible2c8, nullptr, 2, arguments);
}

void DArtImageList::SetSearchIconVisible(int visible) { SetMovieFlag(m_set_search_icon_visible2d8, visible); }

void DArtImageList::Open(int start) {
    SetMenuFlagMask(1, 0);
    SetStateMask(kMaskStart, start);
    SetState(&DArtImageList::StateLoad);
}

void DArtImageList::vf09(float elapsed) {
    if (IsSuspended()) return;
    Update();
    if (m_ui40) sub_140698b90(sub_140698980(), m_ui40, &m_icon2e8);
    OggyBase::vf09(elapsed);
}

void DArtImageList::SetImages(const Image* images, int count, int with_textures) {
    if (!m_ui40) return;
    m_ui40->interface->set_member(m_ui40, m_reset_matrix_item298, nullptr, 0, nullptr);
    const int top_row = GetCurrent().top_row;
    for (int i = 0; i < kImageCount; ++i) {
        const Image& image = images[i];
        const int number = image.number + 1;
        const int index = top_row * kColumnCount + i;
        const int is_in_list = index < count;
        const int is_number_visible = image.is_number_visible && index < count;
        const wchar_t* texture = index < count ? image.texture : images->texture;
        if (with_textures) {
            Argument arguments[2];
            arguments[0].type = 4;
            arguments[0].number = i;
            arguments[1].type = 6;
            arguments[1].wide_string = texture;
            arguments[1].length = static_cast<int>(std::wcslen(texture));
            m_ui40->interface->set_member(m_ui40, m_setup_matrix_texture288, nullptr, 2, arguments);
        }
        {
            Argument arguments[5];
            arguments[0].type = 4;
            arguments[0].number = i;
            arguments[1].type = 3;
            arguments[1].word = image.value84;
            arguments[2].type = 3;
            arguments[2].word = image.value88;
            arguments[3].type = 3;
            arguments[3].word = image.value8c;
            arguments[4].type = 3;
            arguments[4].word = is_in_list;
            m_ui40->interface->set_member(m_ui40, m_update_matrix_item290, nullptr, 5, arguments);
        }
        {
            Argument arguments[3];
            arguments[0].type = 3;
            arguments[0].word = is_number_visible;
            arguments[1].type = 4;
            arguments[1].number = i;
            arguments[2].type = 4;
            arguments[2].number = number;
            m_ui40->interface->set_member(m_ui40, m_set_image_number_visible2c0, nullptr, 3, arguments);
        }
    }
    if (m_ui40) {
        SetMovieNumber(m_init_scroll_bar268, static_cast<unsigned int>(count));
        SetMovieNumber(m_move_scroll_bar270, GetCurrent().top_row);
    }
    SendCursor();
}

void DArtImageList::ClampTopRow(int count) {
    Cursor& current = GetCurrent();
    const int last_top_row = GetLastTopRow(count);
    if (last_top_row < current.top_row) {
        const int rows = current.top_row - last_top_row;
        current.top_row = last_top_row;
        current.cursor = std::min(current.cursor + rows * kColumnCount, kImageCount - 1);
        SendCursor();
    }
}
}}}  // namespace XG::Game::Menu
