#pragma once
#include <cstdint>
#include "Game/Battle/MobStateShareBase.h"

namespace XG {
namespace Game {
namespace Battle {

// ---------------------------------------------------------------------------
// XG::Game::Battle::MobShareStateFw
//
// Neutral Idle / Hover fighter state (MOB_STATE_FW = 0x01).
// Vtable: 0x140f6ec38 (17 slots; extends MobStateShareBase with virtual
// ResetFwState at slot 16). Size: 0x38 bytes.
//
// Manages:
//   - Ground (BAC 0) vs Air hover (BAC 1) idle selection, including forced-
//     hover status (MobGetStatusFlags & 0x10) and ground-only lock (Mob+0x78
//     & 0x1000).
//   - Guard-end (GetGuardEndBacId) and Exhaustion/Fatigue transition chains
//     (ground 0x44 -> 0x45 -> 0x46, air 0x47 -> 0x48 -> 0x49) gated on
//     Mob+0x68 bit 2.
//   - Locked-on vertical hover tilt (BAC 0xbe look-up / 0xbf look-down when
//     clamped target pitch [-80 deg, +80 deg] differs from current pitch by
//     > 20 deg for >= 30 frames = 0x1e0000 in 16.16 fixed-point frames).
//   - Steep-slope ground landing transition (|roll| > 30 deg -> table 4).
// ---------------------------------------------------------------------------
class MobShareStateFw : public MobStateShareBase {
public:
    explicit MobShareStateFw(Mob* mob) : MobStateShareBase(mob, MOB_STATE_FW, -1), m_hoverTiltTimer28(0) {
        ResetFwState();
    }

    virtual void OnEnter();                    // 0x14012bf00 (vtable slot 1)
    virtual int OnUpdate(float dt);            // 0x14012c110 (vtable slot 3)
    virtual void ResetFwState();               // 0x14012c4e0 (vtable slot 16)

    int SelectHoverTiltBac(float pitchRad, int* outBacId);  // 0x14012c460
    int UpdateHoverTilt(float dt);                          // 0x14012c4f0

public:
    int m_hoverTiltTimer28;      // +0x28 (16.16 fixed-point frames at 60 FPS; threshold 0x1e0000 = 30f)
    int m_pendingEndBac2c;       // +0x2c (one-shot guard/exhaustion end BAC ID, or -1)
    uint32_t m_prevFlags68_30;   // +0x30 (snapshot of Mob+0x68; bit 2 = fatigue/exhaustion)
    int m_prevIdleVariant34;     // +0x34 (snapshot of MobGetIdleVariant 0x1400c92a0)
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
