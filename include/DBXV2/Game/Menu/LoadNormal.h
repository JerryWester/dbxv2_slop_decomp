#pragma once
#include "Game/Menu/Load.h"

namespace XG {
namespace Eva { class EmTextureContainer; }
namespace Game { namespace Menu {
// Loading screen (LOAD.iggy) with one illustration. RTTI names Menu::Load as
// the direct parent; own virtuals are ??_G, vf09 and vf18. LoadQuest and
// Quest::AreaChange::LoadAreaChange derive from it. GUESS: member names.
class LoadNormal : public Load {
public:
    explicit LoadNormal(int kind);      // 0x140561dc0
    ~LoadNormal() override;             // 0x140561f30
    void vf09(float elapsed) override;  // 0x140562110
    void vf18() override;               // 0x140562460

    int GetKind() const;                // 0x1404c3b10, folded getter

private:
    enum { kNameSize = 0x20 };

    void SelectIllust();                                // 0x140562530
    static void OnMovieDeleted(Common::OggyUiPrefix* ui);  // 0x1405624c0

    int m_kind;                            // +0x1f0, first argument of the movie
    Eva::EmTextureContainer* m_textures;   // +0x1f8
    wchar_t m_name[kNameSize];             // +0x200, texture name of the illustration
    int m_illust;                          // +0x240, -1 = none
    unsigned char m_unknown248[8];         // +0x248, tail storage of unknown meaning, never set
};
static_assert(sizeof(LoadNormal) == 0x250, "allocation in Event::SingleRoom::Start");
}}}  // namespace XG::Game::Menu
