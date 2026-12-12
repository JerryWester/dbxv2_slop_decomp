// XG::Game::Common::ScrFade
#include "XG/Heap.h"
#include "Game/Common/ScrFade.h"
#include "Game/Common/FrameTiming.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmDrawUtil.h"

namespace XG {
namespace Game {
namespace Common {

struct ScrFadePauseObj1415681E0 {
    int IsPaused();  // 0x1403795a0
};

struct ScrFadeFlags1415681B8 {
    unsigned char unk00[0xc8];
    unsigned int flags;  // 0xc8
};

extern ScrFadePauseObj1415681E0* dat_1415681e0;
extern ScrFadeFlags1415681B8* dat_1415681b8;

ScrFade::Color::Color(unsigned int c) : rgba(c) {}

ScrFade::ScrFade() {
    m_enable = 1;
    m_color.rgba = 0;
    m_sub_scene = 0x2b;
    m_priority_user = 0;
    m_mode = 0;
    m_state = -1;
    m_elapsed = 0.0f;
    m_duration = 20.0f;
    m_draw_color = 0;
}

unsigned char ScrFade::GetAlpha() const {
    return m_color.a;
}

float ScrFade::GetDuration() const {
    return m_duration;
}

int ScrFade::IsDrawable() const {
    if (m_enable == 0 || m_mode == -1 || m_state == -1) {
        return 0;
    }
    if (m_mode == 0 && m_state == 1) {
        return 0;
    }
    return 1;
}

int ScrFade::IsFadeInFinished() const {
    if (m_mode != 0) {
        return 0;
    }
    return m_state == 1;
}

int ScrFade::IsFadeOutFinished() const {
    if (m_mode != 1) {
        return 0;
    }
    return m_state == 1;
}

void ScrFade::Render() {
    if (m_enable == 0 || m_mode == -1 || m_state == -1) {
        return;
    }
    if (m_mode == 0 && m_state == 1) {
        return;
    }

    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmDrawContext* ctx = draw->GetContext(0);
    Eva::EmGeDeviceContext* gdc = draw->GetGeDeviceContext(0);

    gdc->PushPriority();
    gdc->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    gdc->SetPrioritySubScene(m_sub_scene);
    gdc->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0xd));
    gdc->SetPriorityUser(m_priority_user);
    gdc->ApplyPriority();

    gdc->SetZBufferState(1, 1);
    gdc->SetZTestFunc(static_cast<Eva::EmCmpType>(8));
    gdc->SetAlphaTestState(1);
    gdc->SetAlphaTestFunc(static_cast<Eva::EmCmpType>(8), 0);
    gdc->SetCullMode(static_cast<Eva::EmCullMode>(0));

    GE::Blend blend;
    blend.value = 0x06250625;
    gdc->SetBlendState(0, blend);

    Afx::ScreenInfo info = *Afx::IFramework::GetInstance()->DoGetScreenInfo(0);

    Eva::EmViewportRange vp;
    vp.x = 0;
    vp.y = 0;
    vp.width = 0;
    vp.height = 0;
    vp.min_z = 0.0f;
    vp.max_z = 0.0f;
    gdc->GetViewport(vp);

    vp.x = info.viewport_x;
    vp.y = info.viewport_y;
    vp.width = info.viewport_width;
    vp.height = info.viewport_height;
    gdc->SetViewport(vp);

    Eva::EmDrawUtil::DrawFullScreenRect2D(ctx, m_draw_color, 0.0f);
    gdc->PopPriority();
}

void ScrFade::SetAlpha(unsigned int alpha) {
    unsigned int clamped = (alpha < 0xffu) ? alpha : 0xffu;
    m_color.rgba = (m_color.rgba & 0x00ffffffu) | (clamped << 24);
}

void ScrFade::SetColor(const Color& color) {
    m_color.rgba = color.rgba;
}

void ScrFade::SetDuration(float duration) {
    m_duration = duration;
}

void ScrFade::SetAlphaFloat(float alpha) {
    float scaled = alpha * 255.0f;
    if (scaled < 0.0f) {
        scaled = 0.0f;
    }
    unsigned int v = static_cast<unsigned int>(scaled);
    unsigned int clamped = (v < 0xffu) ? v : 0xffu;
    m_color.rgba = (m_color.rgba & 0x00ffffffu) | (clamped << 24);
}

void ScrFade::StartFadeIn() {
    m_mode = 0;
    m_state = 0;
    m_elapsed = 0.0f;
}

void ScrFade::StartFadeOut() {
    m_mode = 1;
    m_state = 0;
    m_elapsed = 0.0f;
}

void ScrFade::Stop() {
    m_mode = -1;
    m_state = -1;
    m_elapsed = 0.0f;
}

void ScrFade::Update() {
    float step = GetFrameDelta() * 60.0f;
    if (m_state == -1) {
        return;
    }
    if (Afx::IFramework::GetInstance()->vf15() != 0) {
        step = 0.0f;
    }
    if (dat_1415681e0->IsPaused() != 0) {
        if ((dat_1415681b8->flags & 0x80) == 0) {
            step = 0.0f;
        }
    }
    m_elapsed += step;
    if (m_elapsed >= m_duration) {
        m_elapsed = m_duration;
        m_state = 1;
    }
    float ratio = m_elapsed / m_duration;
    if (m_mode == 0 || m_mode == 1) {
        if (ratio < 0.0f) {
            ratio = 0.0f;
        }
        if (ratio > 1.0f) {
            ratio = 1.0f;
        }
        if (m_mode == 0) {
            ratio = 1.0f - ratio;
        }
    }
    unsigned int a = static_cast<unsigned int>(static_cast<float>(m_color.a) * ratio);
    if (a > 0xffu) {
        a = 0xffu;
    }
    m_draw_color = (m_color.rgba & 0x00ffffffu) | (a << 24);
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
