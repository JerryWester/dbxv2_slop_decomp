#include "Game/Battle/MobShareStateStep.h"
#include <cmath>
#include "Game/Battle/Mob.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

extern "C" {
// 8-way octant dot-product thresholds and +/-45 degree Y-rotation angles (.data 0x141487e2c..0x141487e40).
extern float g_stepCos22_5;     // 0x141487e2c (0.923880f)
extern float g_stepCos67_5;     // 0x141487e30 (0.382683f)
extern float g_stepNegCos67_5;  // 0x141487e34 (-0.382683f)
extern float g_stepNegCos22_5;  // 0x141487e38 (-0.923880f)
extern float g_stepAnglePos45;  // 0x141487e3c (pi / 4 = 0.785398f)
extern float g_stepAngleNeg45;  // 0x141487e40 (7 * pi / 4 = 5.497787f)

void MobClearStepFlags(Mob* mob, int arg);                                // 0x1400c30d0
Eva::EmVector* MobGetMoveInputDir(Eva::EmVector* outDir, Mob* mob);       // 0x14011f340
void MobWorldToLocalDir(Mob* mob, Eva::EmVector* inOutDir);               // 0x1400df180
void MobSetFaceDir(Mob* mob, const Eva::EmVector* dir, int flag);         // 0x1400d8e90
void MobPlayAction(Mob* mob, int bacId);                                  // 0x1400c3be0
}

inline Eva::EmVector MobForward1CD0(const Mob* mob) {
    return *reinterpret_cast<const Eva::EmVector*>(reinterpret_cast<const uint8_t*>(mob) + 0x1cd0);
}

__forceinline Eva::EmVector RotateVecY(const Eva::EmVector& v, float angle) {
    float s = std::sin(angle);
    float c = std::cos(angle);
    const Eva::EmMatrix& identity = Eva::EmMathConst::mIdentity;
    Eva::EmMatrix m;
    m.Row(0) = identity.Row(0);
    m.Row(1) = identity.Row(1);
    m.Row(2) = identity.Row(2);
    m.Row(3) = identity.Row(3);
    m.m[0][0] = c;
    m.m[0][2] = -s;
    m.m[2][0] = s;
    m.m[2][2] = c;
    Eva::EmVector out;
    out.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.y), m.r[1]), _mm_mul_ps(_mm_set1_ps(v.x), m.r[0])),
                                  _mm_mul_ps(_mm_set1_ps(v.z), m.r[2])), m.r[3]);
    return out;
}

}  // namespace

// 0x140136630
void MobShareStateStep::OnEnter() {
    MobStateShareBase::OnEnter();

    MobClearStepFlags(m_mob08, 0);

    Eva::EmVector tmpInput;
    Eva::EmVector inputDir = *MobGetMoveInputDir(&tmpInput, m_mob08);
    Eva::EmVector fwd = MobForward1CD0(m_mob08);
    float dot = inputDir.x * fwd.x + inputDir.y * fwd.y + inputDir.z * fwd.z;
    MobWorldToLocalDir(m_mob08, &inputDir);

    int bacId = GetRunStartBacId();  // Forward step BAC (0x0d/0x0e)
    if (dot < g_stepCos22_5) {
        if (dot >= g_stepCos67_5) {
            fwd = RotateVecY(fwd, inputDir.x > 0.0f ? g_stepAngleNeg45 : g_stepAnglePos45);
            MobSetFaceDir(m_mob08, &fwd, 0);
        } else if (dot <= g_stepNegCos22_5) {
            bacId = GetRunLoopBacId();  // Backward step BAC (0x0f/0x10)
        } else if (dot <= g_stepNegCos67_5) {
            bacId = GetRunLoopBacId();
            float angle = (inputDir.x > 0.0f) ? g_stepAnglePos45 : g_stepAngleNeg45;
            fwd = RotateVecY(fwd, angle);
            MobSetFaceDir(m_mob08, &fwd, 0);
        } else if (inputDir.x > 0.0f) {
            bacId = GetRunStopBacId();  // Right step BAC (0x11/0x12)
        } else {
            bacId = GetDashBacId();     // Left step BAC (0x13/0x14)
        }
    }

    MobPlayAction(m_mob08, bacId);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
