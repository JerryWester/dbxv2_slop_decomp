#include "Game/Common/FrameTiming.h"
#include "xgcore/Afx/IFramework.h"

#include <cmath>
#include <cstring>

namespace XG {
namespace Game {
namespace Common {

float g_render_frame_rate = 60.0f;
float g_nominal_frame_rate = 60.0f;
float g_frame_delta_scale = 1.0f;
bool g_clamp_frame_delta;
bool g_average_frame_delta;
bool g_average_measured_frame_rate;

float g_nominal_frame_delta;
float g_frame_delta;
int g_reset_frame_delta;
int g_use_scaled_frame_delta;
int g_suspend_frame_delta;
int g_double_rate;
float g_measured_frame_rate;

namespace {

constexpr int sample_count = 25;
constexpr float measured_delta_minimum = 1.0e-7f;
constexpr float measured_rate_default = 150.0f;
constexpr int fixed_point_scale = 65536;
float frame_delta_samples[sample_count];
int frame_delta_sample_index;

__forceinline float scaledFrameDelta() {
    if (Afx::IFramework::GetInstance()->vf15())
        return 0.0f;
    return g_frame_delta_scale * g_nominal_frame_delta;
}

// Sum the four SIMD lanes in the same order as the frame-delta filter.
float averageFrameDelta(float sample) {
    frame_delta_samples[frame_delta_sample_index] = sample;
    frame_delta_sample_index = (frame_delta_sample_index + 1) % sample_count;
    __m128 even = _mm_setzero_ps();
    __m128 odd = _mm_setzero_ps();
    for (int i = 0; i < sample_count - 1; i += 8) {
        even = _mm_add_ps(even, _mm_loadu_ps(frame_delta_samples + i));
        odd = _mm_add_ps(odd, _mm_loadu_ps(frame_delta_samples + i + 4));
    }
    const auto partial = _mm_add_ps(even, odd);
    const auto pairs = _mm_add_ps(_mm_movehl_ps(partial, partial), partial);
    const auto total = _mm_add_ss(pairs, _mm_shuffle_ps(pairs, pairs, 0xf5));
    return (_mm_cvtss_f32(total) + frame_delta_samples[sample_count - 1]) * (1.0f / sample_count);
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
                return g_frame_delta_scale * g_nominal_frame_delta;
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
        if (g_double_rate)
            return 2.0f * delta;
        return delta;
    }
    if (g_suspend_frame_delta)
        return 0.0f;
    return g_frame_delta;
}

float GetFrameRateMultiplier() {
    if (g_double_rate)
        return 0.5f * g_render_frame_rate;
    return 1.0f * g_render_frame_rate;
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

void UpdateFrameDelta() {
    if (g_reset_frame_delta) {
        g_frame_delta = g_nominal_frame_delta;
        // The history is seeded with the nominal value's raw float bits.
        for (float& sample : frame_delta_samples)
            std::memcpy(&sample, &g_nominal_frame_delta, sizeof(sample));
        g_reset_frame_delta = 0;
        return;
    }

    auto* framework = Afx::IFramework::GetInstance();
    const int timing_enabled = framework->vf59();
    float maximum = g_nominal_frame_delta;
    if (!timing_enabled)
        maximum *= 2.0f;

    float delta = 0.0f;
    if (framework->DoGetTimer()->GetElapsedTime() > 0.0f) {
        const float elapsed = framework->vf21()->GetElapsedTime();
        delta = elapsed / static_cast<float>(framework->vf58());
    }
    if (g_average_frame_delta && delta > 0.0f)
        delta = averageFrameDelta(delta);
    if (g_clamp_frame_delta && delta > maximum)
        delta = maximum;
    if (std::fabs(delta - g_nominal_frame_delta) / g_nominal_frame_delta < 0.01f)
        delta = g_nominal_frame_delta;

    const int fixed = _mm_cvtt_ss2si(_mm_set_ss((g_render_frame_rate * delta) * fixed_point_scale));
    const auto fractional = static_cast<unsigned int>(fixed) & (fixed_point_scale - 1);
    const float frames = static_cast<float>(fractional) / fixed_point_scale + static_cast<float>(fixed >> 16);
    g_frame_delta = frames * g_nominal_frame_delta;
}

void UpdateMeasuredFrameRate() {
    if (g_average_measured_frame_rate && !g_average_frame_delta) {
        if (g_measured_frame_rate < measured_delta_minimum)
            g_measured_frame_rate = measured_rate_default;
        static float samples[sample_count] = {
            150, 150, 150, 150, 150, 150, 150, 150, 150, 150,
            150, 150, 150, 150, 150, 150, 150, 150, 150, 150,
            150, 150, 150, 150, 150,
        };
        static int index;
        const float delta = GetFrameDelta();
        if (delta > measured_delta_minimum) {
            samples[index] = 1.0f / delta;
            index = (index + 1) % sample_count;
            float sum = 0.0f;
            for (float sample : samples)
                sum += sample;
            g_measured_frame_rate = sum * (1.0f / sample_count);
            if (g_measured_frame_rate < 30.0f)
                g_measured_frame_rate = 30.0f;
            else if (g_measured_frame_rate > 250.0f)
                g_measured_frame_rate = 250.0f;
        }
        return;
    }

    const float delta = GetFrameDelta();
    g_measured_frame_rate = delta > measured_delta_minimum ? 1.0f / delta : measured_rate_default;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
