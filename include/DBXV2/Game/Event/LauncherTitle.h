#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Menu/OggyBaseSe.h"
#include <cstddef>

namespace XG {
namespace Game {
namespace Sound { class Handle; }

namespace Event {

// Opaque view of Menu::LauncherTitle, the login screen. Only what the phase itself calls is
// declared; the class stays unread. GUESS: the names.
class LauncherTitleMenu : public Menu::OggyBaseSe {
public:
    int GetResult();                      // 0x140554da0, folded
    using Common::OggyBase::sub_1402c75d0;  // submits the update job

private:
    unsigned char m_opaque[0x300 - sizeof(Menu::OggyBaseSe)];
};
static_assert(sizeof(LauncherTitleMenu) == 0x300, "place of the state behind it");

// Phase of the launcher title: shows the menu, fades to black at its end and stops the music.
// RTTI: IPhase is the only parent; vtable 0x140fda428. GUESS: the names of the methods, members
// and constants. The functions that lead to login or save code are declared, but not written.
class LauncherTitle : public IPhase {
public:
    static IPhase* Create(int mode);   // 0x1403a2290, with the constructor, not written
    ~LauncherTitle() override;         // ??_G 0x1403a20f0, not written
    void Start() override;             // 0x1403a23e0
    void Update() override;            // 0x1403a2450
    int IsFinished() override;         // 0x1403a2390
    void Finish() override {}
    int GetNextPhase() override;       // 0x1403a2360, 3 or 8, not written

private:
    typedef void (LauncherTitle::*State)();
    enum { kPhaseWithFade = 3 };

    void StateIdle() {}         // folded with the other empty functions (0x14001f580)
    void sub_1403a21c0();       // first state, not written
    void sub_1403a2460();       // state that waits for the menu, not written
    void StateFadeOut();        // 0x1403a2530
    void StateWaitFadeOut();    // 0x1403a24f0
    void StateStopBgm();        // 0x1403a25c0
    void StateWaitBgm();        // 0x1403a2600

    LauncherTitleMenu m_menu10;
    State m_state310;
    int m_is_faded318;
    Sound::Handle* m_bgm320;
};
static_assert(sizeof(LauncherTitle) == 0x330, "allocation of Create");

}  // namespace Event
}  // namespace Game
}  // namespace XG
