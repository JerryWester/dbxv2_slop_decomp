#pragma once
#include "Game/Quest/Attach/AttachRoll.h"
#include "Game/Quest/MapRoute.h"

namespace XG {
namespace Game {
namespace Quest {
namespace Attach {

// RTTI AttachAllProducation (vtable dat_14110bed8). Moves a quest character
// towards a target cast along the quest map's route: vf02 picks the target
// (FindTarget, filtered and ranked by the vf05 settings) once a start
// condition (m_condition50) holds, then walks the route node by node.
// Adds slots 7-9 to AttachRoll. GUESS: names ("Producation" is the RTTI
// spelling).
class AttachAllProducation : public AttachRoll {
public:
    AttachAllProducation();  // 0x1407cc430
    ~AttachAllProducation() override;

    void vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) override;  // 0x1407cc550
    void vf02(AttachChara* chara, float delta) override;                     // 0x1407cc8e0
    void vf03() override;                                                    // 0x1407cc720
    void vf05(AttachChara* chara, int kind, int value, int extra) override;  // 0x1407cc830
    virtual int StartRoute(AttachChara* chara);              // [7] 0x1407cc760
    virtual int IsRouting(AttachChara* chara);               // [8] 0x1407cc570
    virtual void Route(AttachChara* chara, float delta);     // [9] 0x1407cc5b0

    int FindTarget(AttachChara* chara, int code);             // 0x1407ccba0
    int CondLost(AttachChara* chara, float delta);            // 0x1407ccaf0
    int CondFixed(AttachChara* chara, float delta);           // 0x1407ccb30
    int CondNone(AttachChara* chara, float delta);            // 0x1407ccb40

private:
    void ResetState();

    typedef int (AttachAllProducation::*Condition)(AttachChara* chara, float delta);

    MapRoute m_route08;
    int m_node40 = -1;            // node being walked to
    // Settings (+0x44), four bits each: 0xf filter (1: leaving casts only,
    // 2: other side, 4: same side), 0xf0 distance (0x10: nearest, 0x20:
    // farthest), 0xf00 life (0x100: lowest, 0x200: highest); 0x1000: the
    // target is fixed (m_code58).
    unsigned int m_flags44 = 0;
    int m_player48 = -1;          // target player
    int m_steps4c = 0;
    unsigned int m_condition50 = 0;      // index into m_conditions60
    float m_wait54 = -1.0f;
    int m_code58 = -1;            // fixed target chara code
    Condition m_conditions60[3];
};

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
