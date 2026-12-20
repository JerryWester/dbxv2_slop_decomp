#pragma once
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateStep : MobStateShareBase
// Vtable: 0x140f6f578 (16 virtual slots: [0..15] from MobStateShareBase;
//         slot [3] OnUpdate is ICF-folded shared_vfunc_14012F230)
// Size: 0x28 bytes
//
// Core fighter 8-way Step / Vanish-Step state (MOB_STATE_STEP = 0x03):
// - OnEnter (0x140136630): computes dot(inputDir, Mob::m_forward1cd0) and
//   local lateral sign (MobWorldToLocalDir 0x1400df180) to classify movement
//   into 8 octants around cos(22.5 deg)=0.923880 and cos(67.5 deg)=0.382683:
//     * Forward       (dot >=  0.923880): Step Forward BAC (vtable +0x48, 0x0d/0x0e)
//     * Fwd-Diagonal  (0.382683..0.923880): Step Forward BAC + rotate facing +/-45 deg
//     * Backward      (dot <= -0.923880): Step Back BAC (vtable +0x50, 0x0f/0x10)
//     * Back-Diagonal (-0.923880..-0.382683): Step Back BAC + rotate facing +/-45 deg
//     * Right         (|dot| < 0.382683, localX > 0): Step Right BAC (vtable +0x58, 0x11/0x12)
//     * Left          (|dot| < 0.382683, localX <= 0): Step Left BAC (vtable +0x60, 0x13/0x14)
//   Note: MobStateShareBase slots [9..12] (+0x48..+0x60) supply the 4 ground/air
//   directional step BAC pairs (0x0d/0x0e, 0x0f/0x10, 0x11/0x12, 0x13/0x14).
// ---------------------------------------------------------------------------
class MobShareStateStep : public MobStateShareBase {
public:
    explicit MobShareStateStep(Mob* mob) : MobStateShareBase(mob, MOB_STATE_STEP, -1) {}

    int OnUpdate(float dt) override;  // [3] 0x14012f230 (folded)
    void OnEnter() override;  // [1] 0x140136630
};
static_assert(sizeof(MobShareStateStep) == 0x28, "MobShareStateStep size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
