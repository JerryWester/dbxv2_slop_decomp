#pragma once
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Game {
namespace Menu {

// Controller of the vote menu (vtable 0x1410d81d8). Only its size and the
// members that the owning event phase uses are recovered.
class VoteControl : public Common::Procedure::Single<VoteControl> {
public:
    VoteControl();           // 0x14061d980
    virtual ~VoteControl();  // in 0x14061dfc0
    int IsFinished();        // GUESS: name. ICF 0x1402ecdc0

private:
    unsigned char m_unk48[0x88];
};
static_assert(sizeof(VoteControl) == 0xd0, "vote controller allocation");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
