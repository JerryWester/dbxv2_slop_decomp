#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Game {
namespace Menu {

// Screen that waits for the installation of the game. Only its size and the
// members that its event phase uses are recovered. GUESS: method names.
class WaitInstall : public Common::Procedure::Single<WaitInstall> {
public:
    WaitInstall();  // 0x14062bc10
    virtual ~WaitInstall();
    void Start();      // 0x14062c150
    int IsFinished();  // ICF 0x1402b3150
    void Finish();     // 0x14062bdf0

private:
    unsigned char m_unk48[0x38];
};
static_assert(sizeof(WaitInstall) == 0x80, "allocation in Event::WaitInstall");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
