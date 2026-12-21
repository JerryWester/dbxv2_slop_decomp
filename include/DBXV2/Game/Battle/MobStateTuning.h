#pragma once

namespace XG {
namespace Game {
namespace Battle {

// Tuning constants of the fighter states, most of them in a table at 0x140f6e4f0 to
// 0x140f6e520.
// The game reads them from memory at every use, so they are not literals in its
// source. The names are guesses from the callers.
extern "C" {
extern const float g_moveSoundRange140f6e4b8;     // 0x140f6e4b8 (100.0): range of the movement sound
extern const float g_stickDashTilt140f6e4f0;     // 0x140f6e4f0 (0.6): stick tilt that starts a dash or a chase
extern const float g_stickKeepRunTilt140f6e4f4;  // 0x140f6e4f4 (0.55): stick tilt that keeps a run going
extern const float g_stickJumpTilt140f6e4fc;     // 0x140f6e4fc (0.6): stick tilt that turns a jump into a dash
extern const float g_stickSkillTilt140f6e500;    // 0x140f6e500 (0.2): stick tilt that aims a skill
extern const float g_stateTuning140f6e520;       // 0x140f6e520 (0.5)
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
