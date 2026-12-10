#include "XG/Heap.h"
#include "Game/Menu/LobbyMenuHud.h"
#include <cstdint>
#include <cstddef>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names and opaque service types. Bodies stay external.
extern const char* const g_lobby_menu_hud_resources[2];
extern void* g_141568310;
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);
void sub_1402c8420(OggyBase* self, int first, int second);
void sub_1402c82a0(OggyBase* self, int index, unsigned int value);
int sub_14066d5a0(OggyBase* self);
void* sub_14004b9b0(void* manager);
unsigned int sub_140833ff0(void* state);
unsigned int sub_140832700(void* state);
unsigned int sub_1408327b0(void* state);
unsigned int sub_140619700();

// GUESS: snapshot view name and member meaning. The initializer writes through
// +0x504; RecordMaster's next field at29c+508 and PlayRecord's next object at
// stack38+508 independently bound this working prefix. No full nominal type.
struct LobbyHudSnapshotPrefix {
    unsigned char unknown00[0x3d4];
    std::uint32_t value3d4;
    unsigned char unknown3d8[0x130];
};
static_assert(sizeof(LobbyHudSnapshotPrefix) == 0x508, "observed working extent");
static_assert(offsetof(LobbyHudSnapshotPrefix, value3d4) == 0x3d4, "observed value");
void sub_14071d310(LobbyHudSnapshotPrefix* snapshot);
void sub_1406553e0(LobbyHudSnapshotPrefix* snapshot);

namespace {
// Both original timing and refresh contain this same bounded read inline.
inline unsigned int ReadOptionalHudCounter() {
    if (sub_140619700()) {
        unsigned int value = sub_1408327b0(sub_14004b9b0(g_141568310));
        if (value > 999999999u) {
            value = 999999999u;
        }
        return value;
    }
    return 0;
}
}

LobbyMenuHud::LobbyMenuHud() : OggyBaseSe(2, 7) {
    for (int i = 0; i < 2; ++i) {
        sub_1402c8040(this, i, g_lobby_menu_hud_resources[i], 1, 0);
    }
    sub_1402c83e0(this, 0, 1);
    OggyBase::vf05();
}

void LobbyMenuHud::SetFlag(int enabled) {
    sub_1402c82a0(this, 1, enabled != 0);
}

void LobbyMenuHud::ResetValue() {
    sub_1402c82a0(this, 0, 0);
}

void LobbyMenuHud::RefreshCounter() {
    sub_1402c82a0(this, 5, ReadOptionalHudCounter());
    sub_1402c82a0(this, 6, sub_140619700());
}

void LobbyMenuHud::vf09(float elapsed) {
    if (sub_14066d5a0(this)) {
        return;
    }
    if (m_ui40 == nullptr) {
        if (OggyBase::vf07()) {
            OggyBase::vf08(0, -1, -1);
            sub_1402c8420(this, 1, 3);
            sub_1402c82a0(this, 2, sub_140833ff0(sub_14004b9b0(g_141568310)));
            sub_1402c82a0(this, 3, sub_140832700(sub_14004b9b0(g_141568310)));
            LobbyHudSnapshotPrefix snapshot;
            sub_14071d310(&snapshot);
            sub_1406553e0(&snapshot);
            sub_1402c82a0(this, 4, snapshot.value3d4 + 1u);
            sub_1402c82a0(this, 5, ReadOptionalHudCounter());
            sub_1402c82a0(this, 6, sub_140619700());
        }
    } else {
        OggyBase::vf09(elapsed);
    }
}
}}}  // namespace XG::Game::Menu
