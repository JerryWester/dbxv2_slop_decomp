#include "Game/Menu/FrameList.h"
#include "Drv/Action.h"
#include "Drv/ActionMap.h"
#include "Drv/Drv.h"
#include "Game/Menu/CSZenyWindow.h"
#include "Game/Menu/StpDialog.h"
#include "Game/PhotoData.h"

// Drv.h pulls in <objbase.h>, which defines this as struct.
#undef interface

namespace XG { namespace Game { namespace Menu {
// GUESS: names. The frame tables of PhotoData.
struct PhotoFrameRecord {
    int id;  // the rest is not used here
};
struct PhotoFrameTable {
    unsigned char unknown00[8];
    unsigned int count;
};
PhotoFrameRecord* sub_1407b3220(PhotoData* data, int index);  // by address: it belongs to the unlock state

namespace {
const char* s_action_map = "FrameList";
const char* s_action_names[8] = {"UP_DOWN", "LEFT_RIGHT", "A", "B", "UP", "DOWN", "LEFT", "RIGHT"};
// Entries 2 and 3 follow the confirm and cancel buttons of the system.
int s_action_buttons[8] = {-1, -1, 0x10000, 0x20000, 0x1000, 0x2000, 0x4000, 0x8000};
const Drv::ActionType kActionTypes[8] = {Drv::ActionType(3), Drv::ActionType(2)};

// GUESS: name. 32-byte argument of a movie function.
struct FrameUiValue {
    int type;
    int unknown04;
    void* unknown08;
    double number;
    int length;
};
}  // namespace

int FrameList::IsDialogOpen() {
    if (m_zeny2c0 != nullptr && m_zeny2c0->IsLawDialogOpen()) {
        return 1;
    }
    if (m_online2e4 && (m_select2c8 != nullptr || m_shop2b8 != nullptr || m_dialog2d8 != nullptr)) {
        return 1;
    }
    return 0;
}

int FrameList::GetSelectedId() {
    const PhotoFrameRecord* record = sub_1407b3220(PhotoData::GetInstancePtr(), GetIndex());
    return record != nullptr ? record->id : -1;
}

void FrameList::InitScrollBar(unsigned int count) {
    FrameUiValue value;
    value.type = 4;
    value.number = count;
    m_ui40->interface->set_member(m_ui40, m_init_scroll_bar1f8, nullptr, 1, &value);
}

void FrameList::BindPad(int pad) {
    Drv::DeleteActionMap(s_action_map);
    Drv::IActionMap& map = Drv::CreateActionMap(s_action_map);
    for (int i = 0; i < kActionCount; ++i) {
        Drv::IAction* action = &map.Create(s_action_names[i]);
        const int button = s_action_buttons[i];
        const Drv::ActionType type = kActionTypes[i];
        m_actions260[i] = action;
        m_actions260[i]->BindKey(type, pad, button);
    }
    m_pad2a0 = pad;
}

inline int FrameList::GetLastScroll() const {
    return static_cast<int>(m_count2ac / kColumns) - kVisibleRows + (m_count2ac % kColumns != 0 ? 1 : 0);
}

void FrameList::Select(int index) {
    if (m_count2ac == 0) {
        const PhotoFrameTable* table = static_cast<const PhotoFrameTable*>(PhotoData::GetInstancePtr()->GetFrames());
        if (table != nullptr) {
            m_count2ac = table->count;
        }
    }
    const int last = GetLastScroll();
    int row = (index - (kVisibleCount - kColumns)) / kColumns;
    row = row <= 0 ? 0 : row;
    m_scroll2a8 = last >= row ? row : last;
    m_cursor2a4 = index - m_scroll2a8 * kColumns;
    if (m_ui40 != nullptr) {
        FrameUiValue value;
        value.type = 4;
        value.number = m_cursor2a4;
        m_ui40->interface->set_member(m_ui40, m_cursor_move230, nullptr, 1, &value);
        UpdateFrames();
    }
}

void FrameList::SendCursor() {
    FrameUiValue value;
    value.type = 4;
    value.number = m_cursor2a4;
    m_ui40->interface->set_member(m_ui40, m_cursor_move230, nullptr, 1, &value);
}

int FrameList::ScrollRow(int down) {
    int wrapped = 0;
    const int last = GetLastScroll();
    if (down) {
        ++m_scroll2a8;
        if (last < m_scroll2a8) {
            m_scroll2a8 = 0;
            wrapped = 1;
        }
    } else {
        --m_scroll2a8;
        if (m_scroll2a8 < 0) {
            m_scroll2a8 = last;
            wrapped = 1;
        }
    }
    FrameUiValue value;
    value.type = 4;
    value.number = m_scroll2a8;
    m_ui40->interface->set_member(m_ui40, m_move_scroll_bar200, nullptr, 1, &value);
    UpdateFrames();
    return wrapped;
}

int FrameList::MoveCursor(int direction) {
    do {
        switch (direction) {
        case kLeft:
            --m_cursor2a4;
            if (m_cursor2a4 % kColumns == kColumns - 1 || m_cursor2a4 < 0) {
                m_cursor2a4 += kColumns;
            }
            break;
        case kRight:
            ++m_cursor2a4;
            if (m_cursor2a4 % kColumns == 0) {
                m_cursor2a4 -= kColumns;
            }
            break;
        case kUp:
            m_cursor2a4 -= kColumns;
            if (m_cursor2a4 < 0) {
                if (ScrollRow(0)) {
                    m_cursor2a4 += kVisibleCount;
                } else {
                    m_cursor2a4 += kColumns;
                }
            }
            break;
        case kDown:
            m_cursor2a4 += kColumns;
            if (m_cursor2a4 > kVisibleCount - 1) {
                if (ScrollRow(1)) {
                    m_cursor2a4 -= kVisibleCount;
                } else {
                    m_cursor2a4 -= kColumns;
                }
            }
            break;
        }
    } while (GetIndex() >= static_cast<int>(m_count2ac));
    return 1;
}

void FrameList::StateStoreMessage(float elapsed) {
    if (m_dialog2d8 != nullptr) {
        m_dialog2d8->vf09(elapsed);
        if (!m_dialog2d8->IsSuspended()) {
            return;
        }
        if (m_dialog2d8 != nullptr) {
            delete m_dialog2d8;
            m_dialog2d8 = nullptr;
        }
    }
    m_state250 = &FrameList::StateSyncStore;
}
}}}  // namespace XG::Game::Menu
