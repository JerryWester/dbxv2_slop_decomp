#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
// Third movie (OSQ_ARCHIVE_3.iggy) of the story quest archive, owned by
// OsqArchive like OsqArchiveUI1 and OsqArchiveUI2. RTTI names OggyBaseSe as the
// direct base. It only has the four start/end methods. GUESS: function and
// member names.
class OsqArchiveUI3 : public OggyBaseSe {
public:
    OsqArchiveUI3();              // 0x1406365c0
    ~OsqArchiveUI3() override;    // 0x140636630
    void vf09(float elapsed) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf09(elapsed);
        }
    }
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }

    void Create();                // 0x140636730
    void Load();                  // 0x1406367e0
    void Unload();                // 0x140636890

    // Folded with the same functions of sibling movies; named after the method table.
    void End(int flag);           // 0x140635c40
    int IsEnded();                // 0x1405de1e0
    int IsLoaded();               // 0x1404e2e70
    int IsStarted();              // 0x1405de1f0
    void Start(int flag);         // 0x140635cf0

private:
    enum { kMethodCount = 4 };

    void UnloadImpl();

    int m_loading;                           // +0x1f0, set once the movie files are requested
    std::uintptr_t m_methods[kMethodCount];  // +0x1f8, movie method handles, see Create
    unsigned char m_unknown218[8];
};
static_assert(sizeof(OsqArchiveUI3) == 0x220, "member size in OsqArchive");
}}}  // namespace XG::Game::Menu
