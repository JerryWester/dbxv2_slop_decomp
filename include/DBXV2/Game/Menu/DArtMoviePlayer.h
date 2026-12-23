#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Job/Helper.h"
#include <string>

namespace XG { namespace Game {
namespace Common {
class CmnDemoPlayer;
}
namespace Menu {
// Plays the movies of the digital art book, which are demo scenes. RTTI names
// Single<DArtMoviePlayer> and Job::Helper (+0x48) as the parents. GUESS: method
// and member names.
class DArtMoviePlayer : public Common::Procedure::Single<DArtMoviePlayer>, public Job::Helper {
public:
    DArtMoviePlayer();           // 0x1404d2140
    virtual ~DArtMoviePlayer();  // 0x1404d2270, ??_G 0x1404d2330

    void Stop();                 // 0x1404d23c0, with a fade
    int IsFadeOutStart();        // 0x1404d23f0, the screen is still covered
    int IsFinished();            // 0x1404d2450
    int IsLoaded();              // 0x1404d2470
    int IsPlaying();             // 0x1404d24a0
    int IsFadeInStart();         // 0x1404d24b0, the screen is still covered
    void Load(const char* name, int play);  // 0x1404d2520
    int Play();                  // 0x1404d2730, 0 if it cannot start now

private:
    void Release();                       // 0x1404d2b40
    void Update(Job::HandlePrefix* job);  // folded: 0x1404d2510

    void StateLoad();     // 0x1404d2870
    void StateWait();     // 0x1404d2aa0
    void StatePlay();     // 0x1404d28d0
    void StateFadeOut();  // 0x1404d2810
    void StateEnd();      // 0x1404d2780

    int m_play60;
    int m_is_started64;
    int m_stop68;
    int m_is_finished6c;
    Job::HandlePrefix* m_update_job70;
    Common::CmnDemoPlayer* m_player78;
    std::string m_name80;
};
static_assert(sizeof(DArtMoviePlayer) == 0xa0, "end of the name");
} } }
