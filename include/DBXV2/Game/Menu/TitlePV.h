#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Job/Helper.h"
#include <string>

namespace XG { namespace Game {
namespace Common {
class CmnDemoPlayer;
}
namespace Menu {
// Plays the demo scenes of the title screen. RTTI names Single<TitlePV> and
// Job::Helper (+0x48) as the parents. GUESS: method and member names.
class TitlePV : public Common::Procedure::Single<TitlePV>, public Job::Helper {
public:
    TitlePV();           // 0x14060c3d0
    virtual ~TitlePV();  // ??_G 0x14060c550

    void Load(std::string name);  // 0x14060c670
    // Plays the demo; an empty name stands for the one that is loaded.
    void Play(std::string name);  // 0x14060cb00

private:
    void Release();                       // 0x14060c5e0
    void Draw(Job::HandlePrefix* job);    // 0x14060c7e0, job section 0x17
    void Update(Job::HandlePrefix* job);  // folded: 0x1404d2510, job section 0x13

    void StateStart();                    // 0x14060cab0
    void StateLoad();                     // 0x14060ca10
    void StatePlay();                     // 0x14060c850
    void StateEnd();                      // 0x14060c820

    int m_is_loaded60;
    int m_is_released64;
    int m_is_started68;
    Job::HandlePrefix* m_update_job70;
    Job::HandlePrefix* m_draw_job78;
    Common::CmnDemoPlayer* m_player80;
    std::string m_name88;
};
static_assert(sizeof(TitlePV) == 0xa8, "end of the name");
} } }
