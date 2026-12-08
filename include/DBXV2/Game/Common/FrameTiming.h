#pragma once

namespace XG {
namespace Game {
namespace Common {

float GetFrameDelta();
float GetScaledFrameDelta();
float GetNominalFrameRate();
float GetEffectiveFrameRate();
float GetRenderFrameRate();
float GetMeasuredFrameRate();
float GetFrameRateRatio();
float GetNominalFrameDelta();
float GetFrameDeltaScale();
float GetFrameRateMultiplier();
int UsesScaledFrameDelta();
int IsRenderRate30();
int IsRenderRate60();
int IsDoubleRateEnabled();
int IsLastFrameworkFrame();
bool IsFrameworkTimingEnabled();
void ResetFrameTiming();
void ResetFrameDelta();
void SetScaledFrameDeltaMode(int enable);
void SetFrameDeltaScale(float scale);
void SetFrameworkTimingEnabled(bool enable);
void UpdateFrameDelta();
void UpdateMeasuredFrameRate();

}  // namespace Common
}  // namespace Game
}  // namespace XG
