#include "XG/Heap.h"
#include "Game/Demo/SceneParam.h"
#include <string.h>

#include "Game/Battle/SceneCtrl.h"
#include "Game/Common/CommonSceneShadow.h"
#include "Game/Common/GrassActionManager.h"
#include "Game/Common/Scene.h"
#include "Game/Demo/FileName.h"
#include "render_pass_x64/XG/SingletonObj.h"

namespace XG {
namespace Game {
namespace Common {
// Stage table, 73 entries; only the first member, the name, is read here.
struct StageName {
    const char* name;
    unsigned char unknown08[0x20];
};
extern const StageName g_140fa74b8[];
}  // namespace Common

namespace Demo {

enum { kStageNum = 73 };

inline void ShadowSetting::Read() {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        perspective = param.perspective;
        shadow_far = param.shadow_far;
        unknown08 = param.unk40;
        unknown0c = param.unk44;
        unknown10 = param.unk48;
        ortho_proj_scale = param.ortho_proj_scale;
    }
}

inline void ShimmerDofSetting::Read() {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShimmerDOFParam param;
        scene->GetShimmerDof(param);
        enable = param.enable;
        unknown04 = param.v;
    }
}

// The game has these three both as calls and expanded in the destructor.
__forceinline void ShimmerDofSetting::ApplyImpl() {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShimmerDOFParam param;
        scene->GetShimmerDof(param);
        param.enable = enable;
        param.v = unknown04;
        scene->SetShimmerDof(param);
    }
}

__forceinline void ShadowSetting::ApplyImpl() {
    if (Common::Scene* scene = Common::Scene::GetInstancePtr()) {
        Common::ShadowParam param;
        scene->GetShadowParam(param);
        param.perspective = perspective;
        param.shadow_far = shadow_far;
        param.unk40 = unknown08;
        param.unk44 = unknown0c;
        param.unk48 = unknown10;
        param.ortho_proj_scale = ortho_proj_scale;
        scene->SetShadowParam(param);
    }
}

inline void SceneParam::ReleaseStageImpl() {
    if (!m_hasStage) return;
    if (Battle::SceneCtrl* scene = Battle::SceneCtrl::GetInstancePtr()) {
        scene->Update();
        scene->ReleaseStage();
        scene->Finalize();
    }
    m_hasStage = 0;
}

SceneParam::SceneParam() : m_hasStage(0), m_singletons(nullptr) {
    if (Battle::SceneCtrl::GetInstancePtr() == nullptr) {
        SingletonObjList* singletons = new (nullptr, -1, nullptr) SingletonObjList(32);
        m_singletons = singletons;
        if (singletons) {
            singletons->push_back(new (nullptr, -1, nullptr) SingletonObj<Battle::SceneCtrl>(
                new (nullptr, -1, nullptr) Battle::SceneCtrl()));
        }
    }
    m_shadow.m_saved.Read();
    m_shimmerDof.m_saved.Read();
}

SceneParam::~SceneParam() {
    m_shadow.m_saved.ApplyImpl();
    m_shimmerDof.m_saved.ApplyImpl();
    ReleaseStageImpl();
    if (m_singletons) {
        delete m_singletons;
        m_singletons = nullptr;
    }
}

int SceneParam::IsLoaded() {
    if (m_hasStage) {
        Battle::SceneCtrl* scene = Battle::SceneCtrl::GetInstancePtr();
        if (scene && !scene->IsStageLoaded()) return 0;
    }
    return 1;
}

void SceneParam::Load(const FileHeader* file) {
    if (file == nullptr || m_hasStage || m_singletons == nullptr) return;
    if (Battle::SceneCtrl* scene = Battle::SceneCtrl::GetInstancePtr()) {
        int stage = kStageNum;
        const FileRecord* record = static_cast<const FileRecord*>(file->GetSection30());
        const char* name = GetName08(record, reinterpret_cast<const char*>(file));
        if (name) {
            for (int i = 0; i < kStageNum; ++i) {
                if (strcmp(Common::g_140fa74b8[i].name, name) == 0) {
                    stage = i;
                    break;
                }
            }
        }
        scene->Initialize();
        scene->RequestStage(&stage);
        m_hasStage = 1;
    }
}

void SceneParam::ReleaseStage() {
    ReleaseStageImpl();
}

void ShadowSetting::Apply() {
    ApplyImpl();
}

void ShimmerDofSetting::Apply() {
    ApplyImpl();
}

void ShadowSetting::Reset() {
    perspective = 1;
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

void ShimmerDof::SetEnable(int enable) {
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

void ShimmerDof::Set(const ShimmerDofSetting& setting) {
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
    if (!m_hasStage) return;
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
