#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Job/Helper.h"

namespace XG {
namespace Game {
namespace Common {
class CmnDemoPlayer;
}
namespace Menu {

// Screen that waits for the installation of the game: plays a demo scene until
// it ends or a button is pressed. RTTI names Single<WaitInstall> and Job::Helper
// (+0x48) as the parents. GUESS: method and member names.
class WaitInstall : public Common::Procedure::Single<WaitInstall>, public Job::Helper {
public:
    WaitInstall();           // 0x14062bc10
    virtual ~WaitInstall();  // ??_G 0x14062bd70
    void Start();            // 0x14062c150
    int IsFinished();        // ICF 0x1402b3150
    void Finish();           // 0x14062bdf0

private:
    void Update(Job::HandlePrefix* job);  // folded: 0x1404d2510, job section 0x13
    void Draw(Job::HandlePrefix* job);    // folded: 0x14060c7e0, job section 0x17

    void StateStart();  // 0x14062c0f0
    void StateLoad();   // 0x14062c070
    void StatePlay();   // 0x14062bea0
    void StateEnd();    // 0x14062be80

    int m_is_finished60;
    Job::HandlePrefix* m_update_job68;
    Job::HandlePrefix* m_draw_job70;
    Common::CmnDemoPlayer* m_player78;
};
static_assert(sizeof(WaitInstall) == 0x80, "allocation in Event::WaitInstall");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
