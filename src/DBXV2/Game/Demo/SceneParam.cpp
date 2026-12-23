#include "Game/Demo/SceneParam.h"

#include "Game/Battle/SceneCtrl.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/GrassActionManager.h"
#include "Game/Common/Scene.h"

namespace XG {
namespace Game {
namespace Demo {

void ShimmerDofSetting::Apply() {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShimmerDOFParam param;
        scene->GetShimmerDof(param);
        param.enable = enable;
        param.v = unknown04;
        scene->SetShimmerDof(param);
    }
}

void ShadowSetting::Reset() {
    enable = 1;
    shadow_far = 35.0f;
    unknown08 = 0.9f;
    unknown0c = 0.01f;
    unknown10 = 0.01f;
    ortho_proj_scale = 20.0f;
}

void ShimmerDofSetting::Reset() {
    enable = 0;
    unknown04 = 0.0f;
}

void SceneParam::EnableShimmerDof(int enable) {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShimmerDOFParam param;
        scene->GetShimmerDof(param);
        param.enable = enable;
        scene->SetShimmerDof(param);
    }
}

void ShadowFade::Start(const ShadowSetting& setting, int frames) {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        if (frames <= 0) {
            param.shadow_far = setting.shadow_far;
            param.unk40 = setting.unknown08;
            param.unk44 = setting.unknown0c;
            param.unk48 = setting.unknown10;
            param.ortho_proj_scale = setting.ortho_proj_scale;
            scene->SetShadowParam(param);
        } else {
            m_from.shadow_far = param.shadow_far;
            m_from.unknown08 = param.unk40;
            m_from.unknown0c = param.unk44;
            m_from.unknown10 = param.unk48;
            m_from.ortho_proj_scale = param.ortho_proj_scale;
            m_to.shadow_far = setting.shadow_far;
            m_to.unknown08 = setting.unknown08;
            m_to.unknown0c = setting.unknown0c;
            m_to.unknown10 = setting.unknown10;
            m_to.ortho_proj_scale = setting.ortho_proj_scale;
            m_rest = static_cast<float>(frames);
            m_frames = static_cast<float>(frames);
            m_active = 1;
        }
    }
}

void SceneParam::SetShimmerDof(const ShimmerDofSetting& setting) {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShimmerDOFParam param;
        scene->GetShimmerDof(param);
        param.enable = setting.enable;
        param.v = setting.unknown04;
        scene->SetShimmerDof(param);
    }
}

void ShadowFade::SetPerspective(int perspective) {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.perspective = perspective;
        scene->SetShadowParam(param);
    }
}

void SceneParam::RestoreStage() {
    if (!m_changed) return;
    if (Battle::SceneCtrl* scene = Battle::SceneCtrl::GetInstancePtr()) scene->SetupStage();
}

void SceneParam::Update(float delta) {
    if (delta > 0.0f) {
        if (Common::Scene* scene = Common::Scene::GetInstancePtr()) scene->GetGrassActionManager().Update();
    }
    m_shadow.Update(delta);
}

void ShadowFade::Update(float delta) {
    if (!m_active) return;
    float shadow_far = m_to.shadow_far;
    float unknown08 = m_to.unknown08;
    float unknown0c = m_to.unknown0c;
    float unknown10 = m_to.unknown10;
    float ortho_proj_scale = m_to.ortho_proj_scale;
    int active;
    if (m_rest > 0.0f && m_frames > 0.0f) {
        const float rate = 1.0f - m_rest / m_frames;
        shadow_far = (shadow_far - m_from.shadow_far) * rate + m_from.shadow_far;
        unknown08 = (unknown08 - m_from.unknown08) * rate + m_from.unknown08;
        unknown0c = (unknown0c - m_from.unknown0c) * rate + m_from.unknown0c;
        unknown10 = (unknown10 - m_from.unknown10) * rate + m_from.unknown10;
        ortho_proj_scale = (ortho_proj_scale - m_from.ortho_proj_scale) * rate + m_from.ortho_proj_scale;
        active = rate >= 1.0f ? 0 : 1;
    } else {
        active = 0;
    }
    m_active = active;
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.shadow_far = shadow_far;
        param.unk40 = unknown08;
        param.unk44 = unknown0c;
        param.unk48 = unknown10;
        param.ortho_proj_scale = ortho_proj_scale;
        scene->SetShadowParam(param);
    }
    m_rest -= delta * 60.0f;
    if (m_rest < 0.0f) m_rest = 0.0f;
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
