#include "Game/Demo/PostEffect.h"

#include "Eva/EmMath.h"
#include "Game/Pe/Manager.h"
#include "PostFx/PostFxInterface.h"
#include "XG/Heap.h"
#include "render_pass_x64/XG/SingletonObj.h"

namespace XG {

extern template class RENDERPASS_API Singleton<PostFx::PostFxInterface>;

namespace Game {
namespace Demo {
namespace {

inline PostFx::PostFxStateMgrYebis* GetStates() {
    return PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
}

// The interpolation of colors in xgcore (Eva/IEmSpriteAction.cpp).
inline void LerpColor(Eva::EmColor* color, const Eva::EmColor* target, float t) {
    if (t == 0.0f) return;
    const float s = 1.0f - t;
    const float a = color->a * s + target->a * t;
    const float b = color->b * s + target->b * t;
    const float g = color->g * s + target->g * t;
    const float r = color->r * s + target->r * t;
    color->r = r < 0.0f ? 0.0f : r;
    color->g = g < 0.0f ? 0.0f : g;
    color->b = b < 0.0f ? 0.0f : b;
    color->a = a < 0.0f ? 0.0f : a;
}

}  // namespace

inline Dof::Dof() {
    m_saved.Reset();
    m_from.Reset();
    m_to.Reset();
    m_restFrames = 0.0f;
    m_frames = 0.0f;
    m_isActive = 0;
}

inline ColorCorrection::ColorCorrection() {
    m_saved.Reset();
    m_from.Reset();
    m_to.Reset();
    m_restFrames = 0.0f;
    m_frames = 0.0f;
    m_isActive = 0;
}

inline LightShaft::LightShaft() {
    m_saved.Reset();
    m_from.Reset();
    m_to.Reset();
    m_restFrames = 0.0f;
    m_frames = 0.0f;
    m_isActive = 0;
}

PostEffect::PostEffect() : m_singletons(nullptr), m_velocityEnable(0) {
    CreateManager();
    m_dof.Save();
    m_color.Save();
    m_lightShaft.Save();
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        m_velocityEnable = state.u03;
        states->UpdateState(state, 0);
    }
}

inline void PostEffect::CreateManager() {
    if (Pe::Manager::GetInstancePtr() != nullptr) return;
    if (m_singletons != nullptr) {
        delete m_singletons;
        m_singletons = nullptr;
    }
    SingletonObjList* singletons = new (nullptr, -1, nullptr) SingletonObjList(32);
    m_singletons = singletons;
    if (singletons != nullptr) {
        singletons->push_back(
            new (nullptr, -1, nullptr) SingletonObj<Pe::Manager>(new (nullptr, -1, nullptr) Pe::Manager()));
    }
}

inline void SetVelocityEnable(int enable) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    state.u03 = enable != 0;
    states->UpdateState(state, 0);
}

PostEffect::~PostEffect() {
    m_dof.Restore();
    m_color.Restore();
    m_lightShaft.Restore();
    SetVelocityEnable(m_velocityEnable);
    Release();
    if (m_singletons != nullptr) {
        delete m_singletons;
        m_singletons = nullptr;
    }
    if (PostFx::PostFxInterface::GetInstancePtr() != nullptr) {
        if (PostFx::PostFxStateMgrYebis* states = GetStates()) states->UpdateState(m_state, 0);
        PostFx::PostFxColorFilterStateMgrYebis* filters =
            PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxColorFilterStateMgr();
        if (filters != nullptr) filters->UpdateState(m_filter, 0);
    }
}

void PostEffect::StopOwner(Vfx::IVfxOwner* owner) {
    Pe::Manager* manager = Pe::Manager::GetInstancePtr();
    if (manager != nullptr && owner != nullptr) manager->Stop(owner);
}

void PostEffect::Reset() {
    if (Pe::Manager* manager = Pe::Manager::GetInstancePtr()) manager->Reset();
}

int PostEffect::IsLoaded() const {
    if (m_singletons != nullptr) {
        Pe::Manager* manager = Pe::Manager::GetInstancePtr();
        if (manager != nullptr && !manager->IsLoaded()) return 0;
    }
    return 1;
}

void PostEffect::Load(const FileHeader* file) {
    if (file == nullptr || m_singletons == nullptr) return;
    if (Pe::Manager* manager = Pe::Manager::GetInstancePtr()) manager->Load();
}

void PostEffect::Release() {
    if (m_singletons == nullptr) return;
    if (Pe::Manager* manager = Pe::Manager::GetInstancePtr()) manager->Release();
}

void PostEffect::Start() {
    m_dof.Save();
    m_color.Save();
    m_lightShaft.Save();
    Pe::Manager* manager = Pe::Manager::GetInstancePtr();
    if (manager == nullptr) return;
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) states->GetState(m_state, 0);
    PostFx::PostFxColorFilterStateMgrYebis* filters =
        PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxColorFilterStateMgr();
    if (filters != nullptr) filters->GetState(m_filter, 0);
    SetVelocityEnable(0);
    if (m_singletons != nullptr) manager->CreateRuntime();
}

void PostEffect::Update(float seconds) {
    m_dof.Update(seconds);
    m_color.Update(seconds);
    m_lightShaft.Update(seconds);
}

void DofParam::Reset() {
    m_enable = 0;
    m_rangeNear = 0.0f;
    m_value2c = 0.0f;
    m_mode = 0;
    m_value34 = 0;
}

void ColorParam::Reset() {
    m_enable = 0;
    m_value70 = 0.0f;
    m_value74 = 0.0f;
    m_value78 = 0.0f;
    m_value7c = 0.0f;
    m_value80 = 0.0f;
    m_value84 = 0.0f;
    m_value88 = 0.0f;
    m_value8c = 0.0f;
    m_value90 = 0.0f;
    m_value94 = 0.0f;
    m_value98 = 0.0f;
    m_value9c = 0.0f;
    m_valuea0 = 0.0f;
    m_red = 0.0f;
    m_green = 0.0f;
    m_blue = 0.0f;
    m_alpha = 0.0f;
}

void LightShaftParam::Reset() {
    m_enable = 0;
    m_position = Eva::EmMathConst::vW;
    m_valuef0 = 0;
    m_color = Eva::EmMathConst::cOne;
    m_value110 = 1.0f;
    m_value114 = 1.0f;
    m_value118 = 0.25f;
    m_value11c = 1.0f;
    m_value120 = 1.0f;
    m_value124 = 1.0f;
}

void Dof::SetEnable(int enable) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    state.u02 = enable != 0;
    states->UpdateState(state, 0);
}

void Dof::Restore() {
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        state.u02 = m_saved.m_enable != 0;
        state.depth_factor_range_near = m_saved.m_rangeNear;
        state.u2c = m_saved.m_value2c;
        state.depth_factor_mode = m_saved.m_mode;
        state.u34 = m_saved.m_value34;
        states->UpdateState(state, 0);
    }
    m_restFrames = 0.0f;
    m_frames = 0.0f;
    m_isActive = 0;
}

void Dof::Save() {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    m_saved.m_enable = state.u02;
    m_saved.m_rangeNear = state.depth_factor_range_near;
    m_saved.m_value2c = state.u2c;
    m_saved.m_mode = state.depth_factor_mode;
    m_saved.m_value34 = state.u34;
}

void Dof::Start(const DofParam& param, int frames) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    if (frames <= 0) {
        state.depth_factor_range_near = param.m_rangeNear;
        state.u2c = param.m_value2c;
        state.depth_factor_mode = param.m_mode;
        state.u34 = param.m_value34;
        states->UpdateState(state, 0);
        return;
    }
    m_from.m_rangeNear = state.depth_factor_range_near;
    m_from.m_value2c = state.u2c;
    m_from.m_mode = state.depth_factor_mode;
    m_from.m_value34 = state.u34;
    m_to.m_rangeNear = param.m_rangeNear;
    m_to.m_value2c = param.m_value2c;
    m_to.m_mode = param.m_mode;
    m_to.m_value34 = param.m_value34;
    m_frames = m_restFrames = static_cast<float>(frames);
    m_isActive = 1;
}

void ColorCorrection::SetEnable(int enable) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    state.u07 = enable != 0;
    states->UpdateState(state, 0);
}

void ColorCorrection::Restore() {
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        state.u07 = m_saved.m_enable != 0;
        state.u70 = m_saved.m_value70;
        state.u74 = m_saved.m_value74;
        state.u78 = m_saved.m_value78;
        state.u7c = m_saved.m_value7c;
        state.u80 = m_saved.m_value80;
        state.u84 = m_saved.m_value84;
        state.u88 = m_saved.m_value88;
        state.u8c = m_saved.m_value8c;
        state.u90 = m_saved.m_value90;
        state.u94 = m_saved.m_value94;
        state.u98 = m_saved.m_value98;
        state.u9c = m_saved.m_value9c;
        state.ua0 = m_saved.m_valuea0;
        state.ub0.r = m_saved.m_red;
        state.ub0.g = m_saved.m_green;
        state.ub0.b = m_saved.m_blue;
        state.ub0.a = m_saved.m_alpha;
        states->UpdateState(state, 0);
    }
    m_restFrames = 0.0f;
    m_frames = 0.0f;
    m_isActive = 0;
}

void ColorCorrection::Save() {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    m_saved.m_enable = state.u07;
    m_saved.m_value70 = state.u70;
    m_saved.m_value74 = state.u74;
    m_saved.m_value78 = state.u78;
    m_saved.m_value7c = state.u7c;
    m_saved.m_value80 = state.u80;
    m_saved.m_value84 = state.u84;
    m_saved.m_value88 = state.u88;
    m_saved.m_value8c = state.u8c;
    m_saved.m_value90 = state.u90;
    m_saved.m_value94 = state.u94;
    m_saved.m_value98 = state.u98;
    m_saved.m_value9c = state.u9c;
    m_saved.m_valuea0 = state.ua0;
    m_saved.m_red = state.ub0.r;
    m_saved.m_green = state.ub0.g;
    m_saved.m_blue = state.ub0.b;
    m_saved.m_alpha = state.ub0.a;
}

void ColorCorrection::Start(const ColorParam& param, int frames) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    if (frames <= 0) {
        state.u70 = param.m_value70;
        state.u74 = param.m_value74;
        state.u78 = param.m_value78;
        state.u7c = param.m_value7c;
        state.u80 = param.m_value80;
        state.u84 = param.m_value84;
        state.u88 = param.m_value88;
        state.u8c = param.m_value8c;
        state.u90 = param.m_value90;
        state.u94 = param.m_value94;
        state.u98 = param.m_value98;
        state.u9c = param.m_value9c;
        state.ua0 = param.m_valuea0;
        state.ub0.r = param.m_red;
        state.ub0.g = param.m_green;
        state.ub0.b = param.m_blue;
        state.ub0.a = param.m_alpha;
        states->UpdateState(state, 0);
        return;
    }
    m_from.m_value70 = state.u70;
    m_from.m_value74 = state.u74;
    m_from.m_value78 = state.u78;
    m_from.m_value7c = state.u7c;
    m_from.m_value80 = state.u80;
    m_from.m_value84 = state.u84;
    m_from.m_value88 = state.u88;
    m_from.m_value8c = state.u8c;
    m_from.m_value90 = state.u90;
    m_from.m_value94 = state.u94;
    m_from.m_value98 = state.u98;
    m_from.m_value9c = state.u9c;
    m_from.m_valuea0 = state.ua0;
    m_from.m_red = state.ub0.r;
    m_from.m_green = state.ub0.g;
    m_from.m_blue = state.ub0.b;
    m_from.m_alpha = state.ub0.a;
    m_to.m_value70 = param.m_value70;
    m_to.m_value74 = param.m_value74;
    m_to.m_value78 = param.m_value78;
    m_to.m_value7c = param.m_value7c;
    m_to.m_value80 = param.m_value80;
    m_to.m_value84 = param.m_value84;
    m_to.m_value88 = param.m_value88;
    m_to.m_value8c = param.m_value8c;
    m_to.m_value90 = param.m_value90;
    m_to.m_value94 = param.m_value94;
    m_to.m_value98 = param.m_value98;
    m_to.m_value9c = param.m_value9c;
    m_to.m_valuea0 = param.m_valuea0;
    m_to.m_red = param.m_red;
    m_to.m_green = param.m_green;
    m_to.m_blue = param.m_blue;
    m_to.m_alpha = param.m_alpha;
    m_frames = m_restFrames = static_cast<float>(frames);
    m_isActive = 1;
}

void LightShaft::SetEnable(int enable) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    state.u0e = enable != 0;
    states->UpdateState(state, 0);
}

void LightShaft::Restore() {
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        state.u0e = m_saved.m_enable != 0;
        state.light_shaft_source_pos = m_saved.m_position;
        state.uf0 = m_saved.m_valuef0 != 0;
        state.u100 = m_saved.m_color;
        state.u110 = m_saved.m_value110;
        state.u114 = m_saved.m_value114;
        state.u118 = m_saved.m_value118;
        state.u11c = m_saved.m_value11c;
        state.u120 = m_saved.m_value120;
        state.u124 = m_saved.m_value124;
        states->UpdateState(state, 0);
    }
    m_restFrames = 0.0f;
    m_frames = 0.0f;
    m_isActive = 0;
}

void LightShaft::Save() {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    m_saved.m_enable = state.u0e;
    m_saved.m_position = state.light_shaft_source_pos;
    m_saved.m_valuef0 = state.uf0;
    m_saved.m_color = state.u100;
    m_saved.m_value110 = state.u110;
    m_saved.m_value114 = state.u114;
    m_saved.m_value118 = state.u118;
    m_saved.m_value11c = state.u11c;
    m_saved.m_value120 = state.u120;
    m_saved.m_value124 = state.u124;
}

void LightShaft::Start(const LightShaftParam& param, int frames) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    if (frames <= 0) {
        state.light_shaft_source_pos = param.m_position;
        state.u100 = param.m_color;
        state.u110 = param.m_value110;
        state.u114 = param.m_value114;
        state.u118 = param.m_value118;
        state.u11c = param.m_value11c;
        state.u120 = param.m_value120;
        state.u124 = param.m_value124;
        states->UpdateState(state, 0);
        return;
    }
    m_from.m_position = state.light_shaft_source_pos;
    m_from.m_color = state.u100;
    m_from.m_value110 = state.u110;
    m_from.m_value114 = state.u114;
    m_from.m_value118 = state.u118;
    m_from.m_value11c = state.u11c;
    m_from.m_value120 = state.u120;
    m_from.m_value124 = state.u124;
    m_to.m_position = param.m_position;
    m_to.m_color = param.m_color;
    m_to.m_value110 = param.m_value110;
    m_to.m_value114 = param.m_value114;
    m_to.m_value118 = param.m_value118;
    m_to.m_value11c = param.m_value11c;
    m_to.m_value120 = param.m_value120;
    m_to.m_value124 = param.m_value124;
    m_frames = m_restFrames = static_cast<float>(frames);
    m_isActive = 1;
}

void LightShaft::SetValuef0(int enable) {
    PostFx::PostFxStateMgrYebis* states = GetStates();
    if (states == nullptr) return;
    PostFx::PostFxState_Yebis state;
    states->GetState(state, 0);
    state.uf0 = enable != 0;
    states->UpdateState(state, 0);
}

inline void Dof::Update(float seconds) {
    if (!m_isActive) return;
    float rangeNear = m_to.m_rangeNear;
    float value2c = m_to.m_value2c;
    int mode = m_to.m_mode;
    int value34 = m_to.m_value34;
    if (m_restFrames > 0.0f && m_frames > 0.0f) {
        const float ratio = 1.0f - m_restFrames / m_frames;
        rangeNear = (rangeNear - m_from.m_rangeNear) * ratio + m_from.m_rangeNear;
        value2c = (value2c - m_from.m_value2c) * ratio + m_from.m_value2c;
        mode = static_cast<int>((static_cast<float>(mode) - static_cast<float>(m_from.m_mode)) * ratio + static_cast<float>(m_from.m_mode));
        value34 = static_cast<int>((static_cast<float>(value34) - static_cast<float>(m_from.m_value34)) * ratio + static_cast<float>(m_from.m_value34));
        m_isActive = ratio < 1.0f;
    } else {
        m_isActive = 0;
    }
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        state.depth_factor_range_near = rangeNear;
        state.u2c = value2c;
        state.depth_factor_mode = mode;
        state.u34 = value34;
        states->UpdateState(state, 0);
    }
    m_restFrames -= seconds * 60.0f;
    if (m_restFrames < 0.0f) m_restFrames = 0.0f;
}

void ColorCorrection::Update(float seconds) {
    if (!m_isActive) return;
    float value70 = m_to.m_value70;
    float value74 = m_to.m_value74;
    float value78 = m_to.m_value78;
    float value7c = m_to.m_value7c;
    float value80 = m_to.m_value80;
    float value84 = m_to.m_value84;
    float value88 = m_to.m_value88;
    float value8c = m_to.m_value8c;
    float value90 = m_to.m_value90;
    float value94 = m_to.m_value94;
    float value98 = m_to.m_value98;
    float value9c = m_to.m_value9c;
    float valuea0 = m_to.m_valuea0;
    float red = m_to.m_red;
    float green = m_to.m_green;
    float blue = m_to.m_blue;
    float alpha = m_to.m_alpha;
    if (m_restFrames > 0.0f && m_frames > 0.0f) {
        const float ratio = 1.0f - m_restFrames / m_frames;
        value70 = (value70 - m_from.m_value70) * ratio + m_from.m_value70;
        value74 = (value74 - m_from.m_value74) * ratio + m_from.m_value74;
        value78 = (value78 - m_from.m_value78) * ratio + m_from.m_value78;
        value7c = (value7c - m_from.m_value7c) * ratio + m_from.m_value7c;
        value80 = (value80 - m_from.m_value80) * ratio + m_from.m_value80;
        value84 = (value84 - m_from.m_value84) * ratio + m_from.m_value84;
        value88 = (value88 - m_from.m_value88) * ratio + m_from.m_value88;
        value8c = (value8c - m_from.m_value8c) * ratio + m_from.m_value8c;
        value90 = (value90 - m_from.m_value90) * ratio + m_from.m_value90;
        value94 = (value94 - m_from.m_value94) * ratio + m_from.m_value94;
        value98 = (value98 - m_from.m_value98) * ratio + m_from.m_value98;
        value9c = (value9c - m_from.m_value9c) * ratio + m_from.m_value9c;
        valuea0 = (valuea0 - m_from.m_valuea0) * ratio + m_from.m_valuea0;
        red = (red - m_from.m_red) * ratio + m_from.m_red;
        green = (green - m_from.m_green) * ratio + m_from.m_green;
        blue = (blue - m_from.m_blue) * ratio + m_from.m_blue;
        alpha = (alpha - m_from.m_alpha) * ratio + m_from.m_alpha;
        m_isActive = ratio < 1.0f;
    } else {
        m_isActive = 0;
    }
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        state.u70 = value70;
        state.u74 = value74;
        state.u78 = value78;
        state.u7c = value7c;
        state.u80 = value80;
        state.u84 = value84;
        state.u88 = value88;
        state.u8c = value8c;
        state.u90 = value90;
        state.u94 = value94;
        state.u98 = value98;
        state.u9c = value9c;
        state.ua0 = valuea0;
        state.ub0.r = red;
        state.ub0.g = green;
        state.ub0.b = blue;
        state.ub0.a = alpha;
        states->UpdateState(state, 0);
    }
    m_restFrames -= seconds * 60.0f;
    if (m_restFrames < 0.0f) m_restFrames = 0.0f;
}

void LightShaft::Update(float seconds) {
    if (!m_isActive) return;
    Eva::EmVector position = m_to.m_position;
    Eva::EmColor color = m_to.m_color;
    float value110 = m_to.m_value110;
    float value114 = m_to.m_value114;
    float value118 = m_to.m_value118;
    float value11c = m_to.m_value11c;
    float value120 = m_to.m_value120;
    float value124 = m_to.m_value124;
    if (m_restFrames > 0.0f && m_frames > 0.0f) {
        const float ratio = 1.0f - m_restFrames / m_frames;
        position.v = _mm_sub_ps(position.v, m_from.m_position.v);
        position.v = _mm_mul_ps(position.v, _mm_set1_ps(ratio));
        position.v = _mm_add_ps(position.v, m_from.m_position.v);
        color.Set(m_from.m_color.r, m_from.m_color.g, m_from.m_color.b, m_from.m_color.a);
        LerpColor(&color, &m_to.m_color, ratio);
        value110 = (value110 - m_from.m_value110) * ratio + m_from.m_value110;
        value114 = (value114 - m_from.m_value114) * ratio + m_from.m_value114;
        value118 = (value118 - m_from.m_value118) * ratio + m_from.m_value118;
        value11c = (value11c - m_from.m_value11c) * ratio + m_from.m_value11c;
        value120 = (value120 - m_from.m_value120) * ratio + m_from.m_value120;
        value124 = (value124 - m_from.m_value124) * ratio + m_from.m_value124;
        m_isActive = ratio < 1.0f;
    } else {
        m_isActive = 0;
    }
    if (PostFx::PostFxStateMgrYebis* states = GetStates()) {
        PostFx::PostFxState_Yebis state;
        states->GetState(state, 0);
        state.light_shaft_source_pos = position;
        state.u100 = color;
        state.u110 = value110;
        state.u114 = value114;
        state.u118 = value118;
        state.u11c = value11c;
        state.u120 = value120;
        state.u124 = value124;
        states->UpdateState(state, 0);
    }
    m_restFrames -= seconds * 60.0f;
    if (m_restFrames < 0.0f) m_restFrames = 0.0f;
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
