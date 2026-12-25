#include "XG/Heap.h"
#include <string>
#include "Game/Demo/MainSystem.h"
#include "Game/Demo/Player.h"
#include "Eva/EmDrawContext.h"
#include "Game/Battle/CharacterFileHandle.h"
#include "Game/Common/FileSystemAccess.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/Scene.h"
#include "Game/Common/ScrFade.h"
#include "Game/Demo/Actor.h"
#include "Game/Demo/Caption.h"
#include "Game/Demo/CutTexture.h"
#include "Game/Demo/Movie.h"
#include "Game/Demo/PostEffect.h"
#include "Game/Demo/SceneParam.h"
#include "Game/Demo/SoundPlayer.h"
#include "Game/Demo/Stage.h"

namespace XG {

extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {
namespace Demo {

const char* s_demoFile[] = {"data/demo/", ".dem"};  // 0x141496d80
inline const char* GetFilePart(int part) { return s_demoFile[part]; }

namespace {

inline Eva::EmDrawContext* GetContext(Job::HandlePrefix* job) {
    const unsigned int id = job->GetContextId();
    return Eva::EmDraw::GetInstance()->GetContext(id);
}

inline void SetPriority(Eva::EmGeDeviceContext* device, unsigned int subScene, int pass) {
    device->SetPrioritySubScene(subScene);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(pass));
    device->ApplyPriority();
}

inline Eva::EmVector Lerp(const Eva::EmVector& a, const Eva::EmVector& b, float t) {
    const __m128 scale = _mm_set1_ps(t);
    Eva::EmVector r;
    r.v = _mm_add_ps(_mm_mul_ps(scale, _mm_sub_ps(b.v, a.v)), a.v);
    return r;
}

inline float Min(float a, float b) { return a < b ? a : b; }

}  // namespace

inline float Player::GetDelta() const {
    float delta = Common::GetFrameDelta();
    if (m_isPaused) delta = 0.0f;
    return delta;
}

void Player::CallbackUpdatePhys::Call() {
    Player* player = m_player08;
    if (player == nullptr || player->IsHalted() || player->m_isPaused || player->m_stage == nullptr) return;
    player->m_stage->UpdatePhysics(Common::GetFrameDelta());
}

void Player::QueueDrawActor(Job::HandlePrefix* job) {
    if (m_actor == nullptr) return;
    m_actor->QueueDraw(job);
    m_actor->QueueDraw1(job);
    m_actor->QueueDraw2(job);
    m_actor->QueueDraw7(job);
    m_actor->QueueDraw20(job);
    m_actor->QueueDraw21(job);
    m_actor->QueueDraw22(job);
}

void Player::DrawCutTexture(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    if (m_cutTexture) m_cutTexture->Draw(context);
}

void Player::DrawCaption(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    if (m_caption) m_caption->Draw(context);
}

void Player::DrawMovie(Job::HandlePrefix* job) {
    Eva::EmDrawContext* context = GetContext(job);
    if (m_movie) m_movie->Draw(context);
}

void Player::QueueDrawStage(Job::HandlePrefix* job) {
    if (m_stage == nullptr) return;
    m_stage->QueueDraw();
    m_stage->QueueDraw16();
    m_stage->QueueDraw18();
}

void Player::Stop() {
    if (m_file) m_file->sub_140366c60();
    if (m_sound) m_sound->OnStop();
    m_isStopped = 1;
}

int CutsceneFrameCount::Round() const {
    const float rounded = static_cast<float>(
        static_cast<int>(m_frames28 >= 0.0f ? m_frames28 + 0.5f : m_frames28 - 0.49999994f));
    return static_cast<int>(rounded);
}

void Player::SetPaused(int paused) { m_isPaused = paused; }

void Player::UpdateActor(Job::HandlePrefix* job) {
    if (IsHalted() || m_actor == nullptr) return;
    m_actor->Update(GetDelta());
}

void Player::UpdateCutTexture(Job::HandlePrefix* job) {
    const float delta = Common::GetFrameDelta();
    if (m_cutTexture) m_cutTexture->Update(delta);
}

void Player::Update(Job::HandlePrefix* job) {
    if (m_isStopped) return;
    if (m_file) m_file->m_isPaused0c = m_isPaused;
    float delta = Common::GetFrameDelta();
    Common::ScrFade::GetInstancePtr()->SetSubScene(0x3f);
    if (m_isPaused) delta = 0.0f;
    UpdateLights(delta);
    if (m_sound) m_sound->Update(delta);
    if (m_file) m_file->sub_140366e00(delta);
}

void Player::UpdateCaption(Job::HandlePrefix* job) {
    if (IsHalted() || m_caption == nullptr) return;
    m_caption->Update(GetDelta());
}

void Player::UpdateMovie(Job::HandlePrefix* job) {
    if (IsHalted() || m_movie == nullptr) return;
    m_movie->Update(GetDelta());
}

void Player::UpdatePostEffect(Job::HandlePrefix* job) {
    if (IsHalted() || m_postEffect == nullptr) return;
    m_postEffect->Update(GetDelta());
}

void Player::UpdateSceneParam(Job::HandlePrefix* job) {
    if (IsHalted() || m_sceneParam == nullptr) return;
    m_sceneParam->Update(GetDelta());
}

void Player::UpdateStage(Job::HandlePrefix* job) {
    if (IsHalted() || m_isPaused || m_stage == nullptr) return;
    m_stage->QueueUpdate(Common::GetFrameDelta());
}

void Player::StepStage(Job::HandlePrefix* job) {
    if (IsHalted() || m_isPaused || m_stage == nullptr) return;
    m_stage->StepWorld(Common::GetFrameDelta());
}

void Player::Render(Job::HandlePrefix* job) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmGeDeviceContext* device = draw->GetContext(0)->GetGeDeviceContext();
    Stage* stage = m_stage;
    Common::Scene::GetInstancePtr()->UpdateSystemTime(m_isPaused ? 0.0f : Common::GetFrameDelta());
    if (m_stage) m_stage->SortAll();
    if (m_stage) m_stage->QueueDrawModels();

    device->PushPriority();
    SetPriority(device, 28, 0);
    Common::Scene::GetInstancePtr()->SetEnvMap(
        static_cast<Eva::EmTextureContainer*>(stage ? stage->GetUnknown4030() : nullptr));

    device->PushPriority();
    SetPriority(device, 24, 0);
    Common::Scene::GetInstancePtr()->UpdateCamera();
    Common::Scene::GetInstancePtr()->PreRender();
    device->PopPriority();
    device->ApplyPriority();

    device->PushPriority();
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass->NeedsRestart()) pass->Restart();
    pass->Execute();
    device->PopPriority();
    device->ApplyPriority();

    Common::Scene::GetInstancePtr()->PreRenderMain();
    device->PushPriority();
    SetPriority(device, 26, 2);
    Common::Scene::GetInstancePtr()->ClearMainScene();
    device->PopPriority();
    device->ApplyPriority();

    for (unsigned int i = 0; i < draw->GetContextNum(); ++i) {
        Eva::EmGeDeviceContext* each = draw->GetContext(i)->GetGeDeviceContext();
        each->SetZBufferState(1, 1);
        each->PopPriority();
    }
}

int Player::RequestFile() {
    if (m_givenData40) {
        m_data78 = m_givenData40;
    } else {
        std::string path(GetFilePart(0));
        path += m_name18;
        path += GetFilePart(1);
        Common::ReleaseFile(m_request70);
        m_request70 = Common::RequestFile(path.c_str(), 1, 0x80);
        if (m_request70 == nullptr) return 0;
    }
    return 1;
}

void Player::Start() { m_isStopped = 0; }

void Player::SetUnknown148(int value) { m_unknown148 = value; }

void Player::MoveLight(int light, const LightMove& move) {
    switch (light) {
    case LightMove::LIGHT_0:
        if (m_lights[LightMove::LIGHT_0]) {
            delete m_lights[LightMove::LIGHT_0];
            m_lights[LightMove::LIGHT_0] = nullptr;
        }
        m_lights[LightMove::LIGHT_0] = new (nullptr, -1, nullptr) LightMove;
        *m_lights[LightMove::LIGHT_0] = move;
        break;
    case LightMove::LIGHT_1:
        if (m_lights[LightMove::LIGHT_1]) {
            delete m_lights[LightMove::LIGHT_1];
            m_lights[LightMove::LIGHT_1] = nullptr;
        }
        m_lights[LightMove::LIGHT_1] = new (nullptr, -1, nullptr) LightMove;
        *m_lights[LightMove::LIGHT_1] = move;
        break;
    case LightMove::LIGHT_BACKGROUND:
        if (m_lights[LightMove::LIGHT_BACKGROUND]) {
            delete m_lights[LightMove::LIGHT_BACKGROUND];
            m_lights[LightMove::LIGHT_BACKGROUND] = nullptr;
        }
        m_lights[LightMove::LIGHT_BACKGROUND] = new (nullptr, -1, nullptr) LightMove;
        *m_lights[LightMove::LIGHT_BACKGROUND] = move;
        break;
    }
    UpdateLights(0.0f);
}

void Player::SetFlag2(int enable) {
    if (enable) {
        m_flags38 |= 2;
    } else {
        m_flags38 &= ~2u;
    }
}

void Player::PreRender(Eva::EmDrawContext* context) {
    Player* player = GetCurrent();
    Stage* stage = player ? player->m_stage : nullptr;
    Common::LightingInterface::GetInstancePtr()->Apply(context, 1, Eva::EmMathConst::vW, 0, 0);
    if (stage) {
        Common::Scene* scene = Common::Scene::GetInstancePtr();
        scene->SetEnvMap(static_cast<Eva::EmTextureContainer*>(stage->GetUnknown4030()));
    } else {
        Common::Scene::GetInstancePtr()->SetEnvMap(nullptr);
    }
    Common::Scene::GetInstancePtr()->PreRenderMain();
}

void Player::Draw7(Eva::EmDrawContext* context) {
    Player* player = GetCurrent();
    Actor* actor = player ? player->GetActor() : nullptr;
    Stage* stage = player ? player->GetStage() : nullptr;
    if (actor) actor->Draw7(context);
    if (stage) stage->Draw7(context);
}

inline int LightMove::Update(float delta) {
    const float ratio = m_frames30 == 0.0f ? 1.0f : m_time34 / m_frames30;
    const Eva::EmVector direction = Lerp(m_from10, m_to20, ratio);
    switch (m_light00) {
    case LIGHT_0:
        Common::Scene::GetInstancePtr()->SetLightDir(0, direction.x, direction.y, direction.z);
        break;
    case LIGHT_1:
        Common::Scene::GetInstancePtr()->SetLightDir(1, direction.x, direction.y, direction.z);
        break;
    case LIGHT_BACKGROUND:
        Common::Scene::GetInstancePtr()->SetBGLightDir(direction.x, direction.y, direction.z);
        break;
    }
    const float time = delta * 60.0f + m_time34;
    m_time34 = time < 0.0f ? 0.0f : Min(time, m_frames30);
    return ratio >= 1.0f;
}

void Player::UpdateLights(float delta) {
    if (m_lights[LightMove::LIGHT_BACKGROUND] && m_lights[LightMove::LIGHT_BACKGROUND]->Update(delta)) {
        if (m_lights[LightMove::LIGHT_BACKGROUND]) {
            delete m_lights[LightMove::LIGHT_BACKGROUND];
            m_lights[LightMove::LIGHT_BACKGROUND] = nullptr;
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (m_lights[i] && m_lights[i]->Update(delta)) {
            if (m_lights[i]) {
                delete m_lights[i];
                m_lights[i] = nullptr;
            }
        }
    }
}

}  // namespace Demo
}  // namespace Game
}  // namespace XG
