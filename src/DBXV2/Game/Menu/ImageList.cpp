#include "XG/Heap.h"
#include "Game/Menu/ImageList.h"
#include "Game/Common/LoadIllustManager.h"
#include "XG/OggyManager.h"
#include <algorithm>
#include <cwchar>
#include <string>

// Some SDK header defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
extern const char* g_image_list_files_1414bba18[2];  // movie and textures

void sub_1402ab5d0(wchar_t* output, std::size_t count, const wchar_t* format, ...);
int sub_14066d5d0(OggyBase* self);
// Refresh the button icons of a movie after a change of the controller.
void* sub_140698980();
void sub_140698b90(void* manager, void* ui, int* out);

typedef Common::OggyUiNumberPrefix Argument;

ImageList::ImageList()
    : OggyBaseSe(2, 0), m_is_initialized240(0), m_init_scroll_bar248(0), m_move_scroll_bar250(0),
      m_setup_matrix_texture258(0), m_update_matrix_item260(0), m_put_matrix_texture268(0),
      m_remove_matrix_texture270(0), m_unlock_image278(0), m_cursor_visible280(0), m_cursor_move288(0),
      m_start290(0), m_is_wait298(0), m_end2a0(0), m_is_end_comp2a8(0), m_set_image_num2b0(0), m_push_l1_2b8(0),
      m_push_r1_2c0(0), m_add_filter_text2c8(0), m_set_filter_text2d0(0), m_set_check_visible2d8(0), m_cursor2e0(0),
      m_top_row2e4(0), m_mode2e8(0) {
    for (int i = 0; i < 2; ++i) {
        const std::string file = g_image_list_files_1414bba18[i];
        SetSourceCharacterFile(i, file.c_str(), 1, 1);
    }
    SetFileIndices(0, 1);
    OggyBase::vf05();
    SetState(&ImageList::StateLoad);
    m_icon2ec = -1;
}

inline ImageList::~ImageList() { sub_140790710()->GetTextureSet(19)->SetCount(0); }

inline void ImageList::CallMovie(std::uintptr_t member) {
    if (m_ui40) m_ui40->interface->set_member(m_ui40, member, nullptr, 0, nullptr);
}

inline void ImageList::SetMovieNumber(std::uintptr_t member, double value) {
    Argument argument;
    argument.type = 4;
    argument.number = value;
    m_ui40->interface->set_member(m_ui40, member, nullptr, 1, &argument);
}

inline void ImageList::SendCursor() {
    if (m_ui40) SetMovieNumber(m_cursor_move288, m_cursor2e0);
}

void ImageList::AddFilterText(const wchar_t* text) {
    if (!m_ui40) return;
    wchar_t buffer[0x20] = {};
    sub_1402ab5d0(buffer, 0x20, text);
    Argument argument;
    argument.type = 6;
    argument.wide_string = buffer;
    argument.length = static_cast<int>(std::wcslen(buffer));
    m_ui40->interface->set_member(m_ui40, m_add_filter_text2c8, nullptr, 1, &argument);
}

void ImageList::End() {
    CallMovie(m_end2a0);
    SetState(nullptr);
}

int ImageList::GetTopRow() const { return m_top_row2e4; }
int ImageList::GetIndex() const { return m_cursor2e0 + m_top_row2e4 * kColumnCount; }

int ImageList::IsEndComp() {
    if (!m_ui40) return 0;
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_is_end_comp2a8, &result, 0, nullptr);
    return result.word;
}

int ImageList::IsWait() {
    if (!m_ui40) return 0;
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_is_wait298, &result, 0, nullptr);
    return result.word;
}

int ImageList::PushL1() {
    if (m_ui40) {
        Argument result;
        m_ui40->interface->set_member(m_ui40, m_push_l1_2b8, &result, 0, nullptr);
        return static_cast<int>(result.number);
    }
    return -1;
}

int ImageList::PushR1() {
    if (m_ui40) {
        Argument result;
        m_ui40->interface->set_member(m_ui40, m_push_r1_2c0, &result, 0, nullptr);
        return static_cast<int>(result.number);
    }
    return -1;
}

void ImageList::SetCheckVisible(int visible, int index) {
    if (!m_ui40) return;
    Argument arguments[2];
    arguments[0].type = 3;
    arguments[0].word = visible;
    arguments[1].type = 4;
    arguments[1].number = index;
    m_ui40->interface->set_member(m_ui40, m_set_check_visible2d8, nullptr, 2, arguments);
}

void ImageList::SetCursorVisible(int visible) {
    if (!m_ui40) return;
    Argument arguments[2];  // the movie takes one of them
    arguments[0].type = 4;
    arguments[0].number = visible != 0;
    m_ui40->interface->set_member(m_ui40, m_cursor_visible280, nullptr, 1, arguments);
}

void ImageList::SetFilterText(int index) {
    if (m_ui40) SetMovieNumber(m_set_filter_text2d0, index);
}

void ImageList::SetCursor(int cursor, int top_row) {
    m_cursor2e0 = cursor;
    m_top_row2e4 = top_row;
    SendCursor();
}

void ImageList::Open(int start, int mode) {
    m_mode2e8 = mode;
    SetMenuFlagMask(1, 0);
    SetStateMask(kMaskStart, start);
    SetState(&ImageList::StateLoad);
}

int ImageList::vf07() { return OggyBase::vf07() && HasStateMask(kMaskReady); }

void ImageList::vf11(Eva::EmDrawContext* context) {
    if (IsSuspended() || !HasStateMask(kMaskStart)) return;
    OggyBase::vf11(context);
}

void ImageList::vf09(float elapsed) {
    if (IsSuspended()) return;
    Update();
    if (m_ui40) sub_140698b90(sub_140698980(), m_ui40, &m_icon2ec);
    OggyBase::vf09(elapsed);
}

inline int ImageList::GetLastTopRow(int count) {
    return std::max(0, count / kColumnCount + (count % kColumnCount != 0) - kRowCount);
}

void ImageList::Move(int command, int count) {
    if (!m_ui40 || !sub_14066d5d0(this) || !count) return;
    const int cursor = m_cursor2e0;
    const int last_top_row = GetLastTopRow(count);
    const int rows = m_top_row2e4 - last_top_row;
    if (rows > 0) {
        // The list got shorter: keep the cursor on its picture.
        m_cursor2e0 = cursor + rows * kColumnCount;
        if (m_cursor2e0 >= kImageCount) m_cursor2e0 = std::max(0, std::min(kImageCount - 1, m_cursor2e0));
        m_top_row2e4 = last_top_row;
    }
    MoveCursor(command, count);
    if (cursor != m_cursor2e0) SendCursor();
}

void ImageList::SetImages(const Image* images, int count, int with_textures) {
    if (!m_ui40) return;
    m_ui40->interface->set_member(m_ui40, m_remove_matrix_texture270, nullptr, 0, nullptr);
    for (int i = 0; i < kImageCount; ++i) {
        const int index = m_top_row2e4 * kColumnCount + i;
        const Image& image = images[i];
        int number = image.number;
        if (Common::LoadIllustManager::IsRange1200(image.number))
            number = image.number - 1200;
        else if (Common::LoadIllustManager::IsRange1300(image.number))
            number = image.number - 400;
        ++number;
        const int value08 = image.value08;
        const unsigned int value04 = image.value04;
        const double is_number_visible =
            index < count && !Common::LoadIllustManager::IsRange900(image.number) ? 1.0 : 0.0;
        const wchar_t* texture = index < count ? image.texture : images->texture;
        if (with_textures) {
            Argument arguments[3];
            arguments[0].type = 4;
            arguments[0].number = i;
            arguments[1].type = 4;
            arguments[1].number = i;
            arguments[2].type = 6;
            arguments[2].wide_string = texture;
            arguments[2].length = static_cast<int>(std::wcslen(texture));
            m_ui40->interface->set_member(m_ui40, m_setup_matrix_texture258, nullptr, 3, arguments);
        }
        {
            Argument arguments[5];
            arguments[0].type = 4;
            arguments[0].number = i;
            arguments[1].type = 4;
            arguments[1].number = i;
            arguments[2].type = 4;
            arguments[2].number = value08;
            arguments[3].type = 4;
            arguments[3].number = value04;
            arguments[4].type = 4;
            arguments[4].number = index < count;
            m_ui40->interface->set_member(m_ui40, m_update_matrix_item260, nullptr, 5, arguments);
        }
        {
            Argument arguments[3];
            arguments[0].type = 4;
            arguments[0].number = i;
            arguments[1].type = 4;
            arguments[1].number = is_number_visible;
            arguments[2].type = 4;
            arguments[2].number = number;
            m_ui40->interface->set_member(m_ui40, m_set_image_num2b0, nullptr, 3, arguments);
        }
    }
    m_ui40->interface->set_member(m_ui40, m_put_matrix_texture268, nullptr, 0, nullptr);
    if (m_ui40) {
        Argument total;
        total.type = 4;
        total.number = static_cast<unsigned int>(count);
        m_ui40->interface->set_member(m_ui40, m_init_scroll_bar248, nullptr, 1, &total);
        Argument top_row;
        top_row.type = 4;
        top_row.number = m_top_row2e4;
        m_ui40->interface->set_member(m_ui40, m_move_scroll_bar250, nullptr, 1, &top_row);
    }
}

int ImageList::MoveCursor(int command, int count) {
    if (count) {
        for (;;) {
            switch (command) {
            case kCommandLeft:
                --m_cursor2e0;
                if (m_cursor2e0 % kColumnCount == 3 || m_cursor2e0 < 0) m_cursor2e0 += kColumnCount;
                break;
            case kCommandRight:
                ++m_cursor2e0;
                if (m_cursor2e0 % kColumnCount == 0) m_cursor2e0 -= kColumnCount;
                break;
            case kCommandUp:
                m_cursor2e0 -= kColumnCount;
                if (m_cursor2e0 < 0) {
                    int is_wrapped = 0;
                    const int last_top_row = GetLastTopRow(count);
                    --m_top_row2e4;
                    if (m_top_row2e4 < 0) {
                        is_wrapped = 1;
                        m_top_row2e4 = last_top_row;
                    }
                    if (is_wrapped)
                        m_cursor2e0 += kImageCount;
                    else
                        m_cursor2e0 += kColumnCount;
                }
                break;
            case kCommandDown:
                m_cursor2e0 += kColumnCount;
                if (m_cursor2e0 > kImageCount - 1) {
                    int is_wrapped = 0;
                    const int last_top_row = GetLastTopRow(count);
                    ++m_top_row2e4;
                    if (last_top_row < m_top_row2e4) {
                        is_wrapped = 1;
                        m_top_row2e4 = 0;
                    }
                    if (is_wrapped)
                        m_cursor2e0 -= kImageCount;
                    else
                        m_cursor2e0 -= kColumnCount;
                }
                break;
            case kCommandPrevious:
                m_cursor2e0 -= 1;
                if (m_cursor2e0 < 0) {
                    int is_wrapped = 0;
                    const int last_top_row = GetLastTopRow(count);
                    --m_top_row2e4;
                    if (m_top_row2e4 < 0) {
                        is_wrapped = 1;
                        m_top_row2e4 = last_top_row;
                    }
                    if (is_wrapped)
                        m_cursor2e0 += kImageCount;
                    else
                        m_cursor2e0 += kColumnCount;
                }
                break;
            case kCommandNext:
                m_cursor2e0 += 1;
                if (m_cursor2e0 > kImageCount - 1) {
                    int is_wrapped = 0;
                    const int last_top_row = GetLastTopRow(count);
                    ++m_top_row2e4;
                    if (last_top_row < m_top_row2e4) {
                        is_wrapped = 1;
                        m_top_row2e4 = 0;
                    }
                    if (is_wrapped)
                        m_cursor2e0 -= kImageCount;
                    else
                        m_cursor2e0 -= kColumnCount;
                }
                break;
            }
            const int index = m_top_row2e4 * kColumnCount + m_cursor2e0;
            if (index < count) break;
            if (count <= 0 || command == -1) {
                m_cursor2e0 = 0;
                m_top_row2e4 = 0;
                SendCursor();
                break;
            }
            // Up or down into the gap of the last row: step back to its last picture.
            if (command == kCommandUp || command == kCommandDown) {
                const int column = count % kColumnCount - count + index;
                if (column >= 0 && column < kColumnCount) command = kCommandPrevious;
            }
        }
        return 1;
    }
    return 0;
}

void ImageList::StateLoad() {
    if (!OggyBase::vf07()) return;
    if (!m_ui40 && !HasStateMask(kMaskRequested)) {
        SetStateMask(kMaskRequested, 1);
        OggyBase::vf08(1, -1, 19);
        sub_14066d890(this, 4, 0, 0);
        Argument mode;
        mode.type = 4;
        mode.number = 0.0;
        const std::uintptr_t set_mode = m_ui40->interface->lookup(m_ui40, "setInitializeMode");
        m_ui40->interface->set_member(m_ui40, set_mode, nullptr, 1, &mode);
        const std::uintptr_t initialize = m_ui40->interface->lookup(m_ui40, "imageListInitialize");
        m_ui40->interface->set_member(m_ui40, initialize, nullptr, 0, nullptr);
        m_is_initialized240 = m_ui40->interface->lookup(m_ui40, "isImageListInitialized");
    }
    Argument result;
    m_ui40->interface->set_member(m_ui40, m_is_initialized240, &result, 0, nullptr);
    if (!result.word) return;
    m_init_scroll_bar248 = m_ui40->interface->lookup(m_ui40, "imageListInitScrollBar");
    m_move_scroll_bar250 = m_ui40->interface->lookup(m_ui40, "imageListMoveScrollBar");
    m_setup_matrix_texture258 = m_ui40->interface->lookup(m_ui40, "imageListSetupMatrixTexture");
    m_update_matrix_item260 = m_ui40->interface->lookup(m_ui40, "imageListUpdateMatrixItem");
    m_put_matrix_texture268 = m_ui40->interface->lookup(m_ui40, "imageListPutMatrixTexture");
    m_remove_matrix_texture270 = m_ui40->interface->lookup(m_ui40, "imageListRemoveMatrixTexture");
    m_unlock_image278 = m_ui40->interface->lookup(m_ui40, "imageListUnlockImage");
    m_cursor_visible280 = m_ui40->interface->lookup(m_ui40, "imageListCursorVisible");
    m_cursor_move288 = m_ui40->interface->lookup(m_ui40, "imageListCursorMove");
    m_start290 = m_ui40->interface->lookup(m_ui40, "imageListStart");
    m_is_wait298 = m_ui40->interface->lookup(m_ui40, "imageListIsWait");
    m_end2a0 = m_ui40->interface->lookup(m_ui40, "imageListEnd");
    m_is_end_comp2a8 = m_ui40->interface->lookup(m_ui40, "imageListIsEndComp");
    m_set_image_num2b0 = m_ui40->interface->lookup(m_ui40, "imageListSetImageNum");
    m_push_l1_2b8 = m_ui40->interface->lookup(m_ui40, "imageListPushL1");
    m_push_r1_2c0 = m_ui40->interface->lookup(m_ui40, "imageListPushR1");
    m_add_filter_text2c8 = m_ui40->interface->lookup(m_ui40, "imageListAddFilterText");
    m_set_filter_text2d0 = m_ui40->interface->lookup(m_ui40, "imageListSetFilterText");
    m_set_check_visible2d8 = m_ui40->interface->lookup(m_ui40, "imageListSetCheckVisible");
    if (HasStateMask(kMaskStart)) SetMovieNumber(m_start290, m_mode2e8);
    SetStateMask(kMaskReady, 1);
    SetState(&ImageList::StateWait);
}

void ImageList::StateWait() {
    if (m_ui40 && !HasStateMask(kMaskStart)) Finish();
}
}}}  // namespace XG::Game::Menu
