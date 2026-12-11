#include "XG/Heap.h"
#include "Game/Menu/CSGashaKeyWindow.h"
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
static_assert(offsetof(CSGashaKeyWindow, m_state1e0) == 0x1e0, "state");
static_assert(offsetof(CSGashaKeyWindow, m_close1e8) == 0x1e8, "close request");

// GUESS: external helper/global names and the save-data view types.
struct GashaKeySaveData {
    static bool sub_140924d00();  // reads its own globals; the receiver is unused
};
struct GashaKeySystem {
    GashaKeySaveData* GetSaveData();  // ICF shared_vfunc_14004B9B0
};
extern GashaKeySystem* g_141568310;                // dat_141568310
extern const char* g_gasha_key_window_files[2];    // dat_1414c4170: ttl/GASHA_ITEM.iggy, .iggytex
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
int sub_14066d5a0(OggyBase* self);

__forceinline void CSGashaKeyWindow::RefreshValue() {
    sub_1402c82a0(this, 1, g_141568310->GetSaveData()->sub_140924d00());
}

inline void CSGashaKeyWindow::Open() {
    if (m_state1e0 == 1) {
        sub_1402c82a0(this, 2, 99);
        RefreshValue();
    }
    m_state1e0 = 2;
    m_open1e4 = 0;
}

CSGashaKeyWindow::CSGashaKeyWindow(int open_on_create)
    : OggyBase(2, 3), m_state1e0(0), m_open1e4(open_on_create), m_close1e8(0) {
    sub_1402c8040(this, 0, g_gasha_key_window_files[0], 1, 0);
    sub_1402c8040(this, 1, g_gasha_key_window_files[1], 1, 0);
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void CSGashaKeyWindow::vf12() {
    m_close1e8 = 1;
}

void CSGashaKeyWindow::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    switch (m_state1e0) {
    case 0:
        if (!OggyBase::vf07()) {
            break;
        }
        OggyBase::vf08(1, -1, -1);
        m_state1e0 = 1;
        // fall through
    case 1:
        if (m_open1e4 != 0) {
            Open();
        }
        break;
    case 2:
        if (m_close1e8 != 0) {
            sub_1402c82a0(this, 0, 0);
            m_state1e0 = 3;
        }
        break;
    }
    OggyBase::vf09(elapsed);
}

int CSGashaKeyWindow::Refresh() {
    RefreshValue();
    return 1;
}
}}}  // namespace XG::Game::Menu
