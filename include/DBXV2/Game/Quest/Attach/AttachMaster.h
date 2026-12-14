#pragma once
#include "Game/Quest/Attach/AttachRoll.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// RTTI AttachMaster (vtable dat_14110bfe8). The quest's master (a mentor
// character met in the field): when the player's life drops low enough on
// the master's stage, the master may join in. The chance grows with the
// player's friendship with that master (save data) and the player count.
class AttachMaster : public AttachRoll {
public:
    AttachMaster();  // 0x1407ce7e0
    ~AttachMaster() override {}

    void vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) override;  // 0x1407ce860
    void vf02(AttachChara* chara, float delta) override;  // 0x1407cea30
    void vf03() override;                                  // 0x1407cea10
    int vf04(AttachChara* chara) override;                 // 0x1407ce9f0
    void vf05(AttachChara* chara, int kind, int value, int extra) override;  // 0x1407cea20

    int CanJoin(AttachChara* chara);  // 0x1407ceb20
    void Join(AttachChara* chara);    // 0x1407ced60

private:
    int m_master08;   // the master's id
    int m_stage0c;    // the stage the master waits on, -1 for none
    float m_bonus10;  // friendship bonus
    int m_step14;     // life thresholds passed (2: done)
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
