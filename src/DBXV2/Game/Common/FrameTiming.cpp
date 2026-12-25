#include "Game/Common/FrameTiming.h"
#include "xgcore/Afx/IFramework.h"

#include <cmath>
#include <numeric>
#include <vector>

namespace XG {
namespace Game {
namespace Common {

float g_render_frame_rate = 60.0f;
float g_nominal_frame_rate = 60.0f;
float g_frame_delta_scale = 1.0f;
bool g_clamp_frame_delta;
bool g_average_frame_delta = true;
bool g_average_measured_frame_rate = true;

float g_nominal_frame_delta;
float g_frame_delta;
int g_reset_frame_delta;
int g_use_scaled_frame_delta;
int g_suspend_frame_delta;
int g_double_rate;
float g_measured_frame_rate;

namespace {

constexpr int sample_count = 25;
constexpr int fixed_point_scale = 65536;
float frame_delta_samples[sample_count];
int frame_delta_sample_index;

__forceinline float scaledFrameDelta() {
    if (Afx::IFramework::GetInstance()->vf15())
        return 0.0f;
    return g_nominal_frame_delta * g_frame_delta_scale;
}

}  // namespace

// The retail UCOMISS branches treat unordered operands as equal. Keep that
// behavior under the retail compiler and make it explicit in portable builds.
#ifdef _MSC_VER
#pragma float_control(precise, off, push)
#endif
static __forceinline bool equalOrUnordered(float left, float right) {
#ifdef _MSC_VER
    return left == right;
#else
    return !(left < right || left > right);
#endif
}

float GetFrameRateRatio() {
    float fps;
    if (equalOrUnordered(g_frame_delta, 0.0f))
        fps = g_nominal_frame_rate;
    else
        fps = 1.0f / g_frame_delta;
    return g_nominal_frame_rate / fps;
}

float GetEffectiveFrameRate() {
    if (equalOrUnordered(g_frame_delta, 0.0f))
        return g_nominal_frame_rate;
    return 1.0f / g_frame_delta;
}

int IsRenderRate30() {
    if (equalOrUnordered(g_render_frame_rate, 30.0f))
        return 1;
    return 0;
}

int IsRenderRate60() {
    if (equalOrUnordered(g_render_frame_rate, 60.0f))
        return 1;
    return 0;
}
#ifdef _MSC_VER
#pragma float_control(pop)
#endif

float GetNominalFrameRate() { return g_nominal_frame_rate; }
float GetFrameDeltaScale() { return g_frame_delta_scale; }

float GetFrameDelta() {
    if (!g_suspend_frame_delta) {
        if (g_use_scaled_frame_delta) {
            if (!Afx::IFramework::GetInstance()->vf15())
                return g_nominal_frame_delta * g_frame_delta_scale;
        } else {
            return g_frame_delta;
        }
    }
    return 0.0f;
}

float GetNominalFrameDelta() { return g_nominal_frame_delta; }
float GetRenderFrameRate() { return g_render_frame_rate; }
float GetMeasuredFrameRate() { return g_measured_frame_rate; }

float GetScaledFrameDelta() {
    if (g_use_scaled_frame_delta) {
        const float delta = g_suspend_frame_delta ? 0.0f : scaledFrameDelta();
        return (g_double_rate ? 2.0f : 1.0f) * delta;
    }
    if (g_suspend_frame_delta)
        return 0.0f;
    return g_frame_delta;
}

float GetFrameRateMultiplier() {
    return (g_double_rate ? 0.5f : 1.0f) * g_render_frame_rate;
}

int UsesScaledFrameDelta() { return g_use_scaled_frame_delta; }
int IsDoubleRateEnabled() { return g_double_rate; }

int IsLastFrameworkFrame() {
    auto* framework = Afx::IFramework::GetInstance();
    if (!framework)
        return false;
    const auto* frame = framework->vf26();
    return frame->index == frame->count - 1;
}

bool IsFrameworkTimingEnabled() {
    auto* framework = Afx::IFramework::GetInstance();
    if (!framework)
        return false;
    return framework->vf59() != 0;
}

void ResetFrameTiming() {
    g_frame_delta = g_nominal_frame_delta;
    g_measured_frame_rate = 0.0f;
    g_reset_frame_delta = 1;
}

void ResetFrameDelta() {
    g_frame_delta = g_nominal_frame_delta;
    g_reset_frame_delta = 1;
}

void SetScaledFrameDeltaMode(int enable) { g_use_scaled_frame_delta = enable; }
void SetFrameDeltaScale(float scale) { g_frame_delta_scale = scale; }

void SetFrameworkTimingEnabled(bool enable) {
    auto* framework = Afx::IFramework::GetInstance();
    if (framework)
        framework->vf60(enable);
}

#ifdef _MSC_VER
#pragma float_control(precise, off, push)
#endif
void UpdateFrameDelta() {
    if (g_reset_frame_delta) {
        g_frame_delta = g_nominal_frame_delta;
        for (int i = 0; i < sample_count; ++i)
            frame_delta_samples[i] = g_nominal_frame_delta;
        g_reset_frame_delta = 0;
        return;
    }

    auto* framework = Afx::IFramework::GetInstance();
    const int timing_enabled = framework->vf59();
    float maximum = g_nominal_frame_delta;
    if (!timing_enabled)
        maximum *= 2.0f;

    float delta;
    if (framework->DoGetTimer()->GetElapsedTime() > 0.0f) {
        const float elapsed = framework->vf21()->GetElapsedTime();
        delta = elapsed / static_cast<float>(framework->vf58());
    } else {
        delta = 0.0f;
    }
    if (g_average_frame_delta && delta > 0.0f) {
        frame_delta_samples[frame_delta_sample_index] = delta;
        frame_delta_sample_index = (frame_delta_sample_index + 1) % sample_count;
        float sum = 0.0f;
        for (int i = 0; i < sample_count; ++i)
            sum += frame_delta_samples[i];
        delta = sum / static_cast<float>(sample_count);
    }
    if (g_clamp_frame_delta && delta > maximum)
        delta = maximum;
    if (fabsf(delta - g_nominal_frame_delta) / g_nominal_frame_delta < 0.01f)
        delta = g_nominal_frame_delta;

    const int fixed = static_cast<int>((g_render_frame_rate * delta) * fixed_point_scale);
    const int fractional = fixed & (fixed_point_scale - 1);
    const float frames = static_cast<float>(fractional) / fixed_point_scale + static_cast<float>(fixed >> 16);
    g_frame_delta = frames * g_nominal_frame_delta;
}

void UpdateMeasuredFrameRate() {
    if (g_average_measured_frame_rate && !g_average_frame_delta) {
        if (g_measured_frame_rate < 1.0e-7f)
            g_measured_frame_rate = 150.0f;
        static std::vector<float> samples(25, 150.0f);
        static int index;
        const float delta = GetFrameDelta();
        if (delta > 1.0e-7f) {
            samples[index] = 1.0f / delta;
            index = (index + 1) % sample_count;
            const float sum = std::accumulate(samples.begin(), samples.end(), 0.0f);
            g_measured_frame_rate = sum * (1.0f / sample_count);
            if (g_measured_frame_rate < 30.0f)
                g_measured_frame_rate = 30.0f;
            else if (g_measured_frame_rate > 250.0f)
                g_measured_frame_rate = 250.0f;
        }
        return;
    }

    if (!g_suspend_frame_delta) {
        float delta;
        if (g_use_scaled_frame_delta) {
            if (Afx::IFramework::GetInstance()->vf15()) {
                g_measured_frame_rate = 150.0f;
                return;
            }
            delta = g_nominal_frame_delta * g_frame_delta_scale;
        } else {
            delta = g_frame_delta;
        }
        if (delta > 1.0e-7f) {
            g_measured_frame_rate = 1.0f / delta;
            return;
        }
    }
    g_measured_frame_rate = 150.0f;
}
#ifdef _MSC_VER
#pragma float_control(pop)
#endif

}  // namespace Common
}  // namespace Game
}  // namespace XG
