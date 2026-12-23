#include "Game/Lobby/LobbyBgFill.h"

#include "Game/Common/Scene.h"

namespace XG {
namespace Game {
namespace Common {
float GetRenderFrameRate();
}

namespace Lobby {

namespace {

template <class T>
inline T Min(T a, T b) {
    return a < b ? a : b;
}

template <class T>
inline T Max(T a, T b) {
    return a > b ? a : b;
}

inline float Clamp(float value, float low, float high) {
    return value < low ? low : Min(high, value);
}

inline unsigned int ToChannel(float value) {
    const unsigned int channel = static_cast<unsigned int>(Max(value * 255.0f, 0.0f));
    return Min(channel, 0xffu);
}

inline unsigned int ToArgb(const Eva::EmColor& color) {
    unsigned int rgb = ToChannel(color.r);
    rgb = rgb << 8 | ToChannel(color.g);
    rgb = rgb << 8 | ToChannel(color.b);
    Eva::EmColor32 packed(rgb);
    packed.SetA(ToChannel(color.a));
    return packed.value;
}

inline Eva::EmColor operator*(const Eva::EmColor& a, float s) {
    Eva::EmColor r;
    r.v = _mm_mul_ps(a.v, _mm_set1_ps(s));
    return r;
}

inline bool IsEqual(const Eva::EmColor& a, const Eva::EmColor& b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

// Keeps a part on its way: not below zero or past the end when it grows, not
// below the end or above one when it falls.
inline void Limit(float& value, const float& step, const float& end) {
    if (step > 0.0f) {
        const float v = Clamp(value, 0.0f, end);
        value = v;
    } else if (step < 0.0f) {
        const float v = Clamp(value, end, 1.0f);
        value = v;
    }
}

}  // namespace

LobbyBgFill::LobbyBgFill() {
    m_from.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_to.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_color.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_step.Set(0.0f, 0.0f, 0.0f, 0.0f);
    m_frames = 0;
    m_blendMode = 0;
    m_active = 0;
    m_changing = 0;
}

LobbyBgFill::~LobbyBgFill() {
    if (m_active) {
        Common::Scene* scene = Common::Scene::GetInstancePtr();
        if (scene != nullptr) {
            Common::BgFillParam param;
            scene->GetBgFillPe(param, 0);
            param.enable = 0;
            param.mode = 0;
            param.blend_mode = 0;
            param.unk0c = Eva::EmColor32(0xffffffff).value;
            scene->SetBgFillPe(param, 0);
        }
        m_active = 0;
        m_changing = 0;
    }
}

void LobbyBgFill::Start(const Eva::EmColor& from, const Eva::EmColor& to, unsigned short frames, int blendMode,
                        int keep) {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene == nullptr) {
        return;
    }
    const __m128 begin = from.v;
    const __m128 end = to.v;
    m_from.v = begin;
    m_to.v = end;
    m_frames = frames;
    m_blendMode = blendMode;
    if (!m_changing || !keep) {
        m_color.v = m_from.v;
    }
    Eva::EmColor step = m_to;
    step.v = _mm_sub_ps(step.v, begin);
    m_step = step;
    if (m_frames != 0) {
        m_step.v = _mm_div_ps(step.v, _mm_set1_ps(static_cast<float>(m_frames)));
    }
    Common::BgFillParam param;
    scene->GetBgFillPe(param, 0);
    param.enable = 1;
    param.mode = 0;
    param.blend_mode = m_blendMode;
    param.unk0c = ToArgb(m_color);
    scene->SetBgFillPe(param, 0);
    m_active = 1;
    m_changing = 1;
}

void LobbyBgFill::Update(float dt) {
    if (!m_active || !m_changing) {
        return;
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene == nullptr) {
        return;
    }
    Common::BgFillParam param;
    scene->GetBgFillPe(param, 0);
    const float frames = Common::GetRenderFrameRate() * dt;
    Eva::EmColor color = m_color;
    color.v = _mm_add_ps(color.v, (m_step * frames).v);
    Limit(color.r, m_step.r, m_to.r);
    Limit(color.g, m_step.g, m_to.g);
    Limit(color.b, m_step.b, m_to.b);
    Limit(color.a, m_step.a, m_to.a);
    m_color.v = color.v;
    param.unk0c = ToArgb(color);
    scene->SetBgFillPe(param, 0);
    if (IsEqual(m_color, m_to)) {
        m_changing = 0;
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
