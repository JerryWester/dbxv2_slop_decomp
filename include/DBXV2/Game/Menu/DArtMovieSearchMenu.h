#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/DABookData.h"
#include "Game/Menu/OggyBaseSe.h"
#include <map>
#include <vector>

namespace XG { namespace Game {
namespace Sound {
class Handle;
}
namespace Menu {
class DArtOptionUI;
class DArtSearchSystem;

// Search panel for the movies of the digital art book: lists the groups, the
// selected ones first, and lets the player check and uncheck them. RTTI names
// Single<DArtMovieSearchMenu> and OggyBaseSe (+0x50) as the parents.
// GUESS: method and member names.
class DArtMovieSearchMenu : public Common::Procedure::Single<DArtMovieSearchMenu>, public OggyBaseSe {
public:
    // Both belong to the caller.
    DArtMovieSearchMenu(DArtSearchSystem* search, DArtOptionUI* option);  // 0x1404d38f0
    ~DArtMovieSearchMenu() override;    // ??_G 0x1404d3aa0
    void vf09(float elapsed) override;  // folded: 0x1404c8520
    void vf12() override;               // folded: 0x1404c84c0

private:
    const wchar_t* GetGroupText(int index);  // 0x1404d3b60
    void UpdateList();                       // 0x1404d4930, if the movie asks for it
    void UpdateGuide();                      // 0x1404d4a50

    void StateLoad();    // 0x1404d3e90
    void StateStart();   // 0x1404d48a0
    void StateSelect();  // 0x1404d4430
    void StateReset();   // 0x1404d42e0, asks before it unchecks everything
    void StateEnd();     // 0x1404d3d90

    DArtSearchSystem* m_search240;
    DArtOptionUI* m_option248;
    std::vector<DABookName> m_groups250;
    std::map<int, int> m_selected268;  // the selection when the panel was opened
    Sound::Handle* m_sound278;
};
static_assert(sizeof(DArtMovieSearchMenu) == 0x280, "end of the sound");
} } }
