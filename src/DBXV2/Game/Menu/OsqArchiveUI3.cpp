#include "XG/Heap.h"
#include "Game/Menu/OsqArchiveUI3.h"
#include <cstring>

namespace XG { namespace Game { namespace Menu {
// GUESS: helper/global names. Bodies and storage stay external.
void sub_1402c7810(Common::OggyBase* self);
void sub_1402c8040(OggyBase* self, int index, const char* path, int flags, int resolve);
void sub_1402c83e0(OggyBase* self, int first, int second);

// dat_1414bf1d8: Start, IsStarted, End, IsEnded.
extern const char* g_osq_archive_ui3_methods[];

OsqArchiveUI3::OsqArchiveUI3() : OggyBaseSe(2, 10) {
    OggyBase::vf03();
    m_loading = 0;
    std::memset(m_methods, 0, sizeof(m_methods));
}

// Retail expands the same body in Unload, Load and the destructor.
__forceinline void OsqArchiveUI3::UnloadImpl() {
    sub_1402c7810(this);
    std::memset(m_methods, 0, sizeof(m_methods));
    sub_1402c8200();
    m_loading = 0;
}

inline OsqArchiveUI3::~OsqArchiveUI3() {
    UnloadImpl();
    OggyBase::vf04();
}

void OsqArchiveUI3::Create() {
    sub_1402c7810(this);
    std::memset(m_methods, 0, sizeof(m_methods));
    vf08(0, -1, -1);
    const char* const* name = g_osq_archive_ui3_methods;
    std::uintptr_t* method = m_methods;
    for (int i = 0; i < kMethodCount; ++i) {
        *method++ = m_ui40->interface->lookup(m_ui40, *name++);
    }
}

void OsqArchiveUI3::Load() {
    UnloadImpl();
    sub_1402c8040(this, 0, "data/ui/iggy/OSQ_ARCHIVE_3.iggy", 1, 0);
    sub_1402c8040(this, 1, "data/ui/iggy/OSQ_ARCHIVE_3.iggytex", 1, 0);
    sub_1402c83e0(this, 0, 1);
    vf05();
    m_loading = 1;
}

void OsqArchiveUI3::Unload() {
    UnloadImpl();
}
}}}  // namespace XG::Game::Menu
