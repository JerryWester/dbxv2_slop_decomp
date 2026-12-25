#include "Game/Menu/Main.h"
#include "Game/Menu/MenuListenerJob.h"
#include "Game/Menu/TitleCmn.h"
#include "Afx/IFramework.h"
#include "Eva/EmDrawContext.h"
#include "Eva/EmTextureContainer.h"
#include "Eva/IEmSpriteContainer.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/LightingInterface.h"
#include "Game/Common/MapShadowManager.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SceneShaderParam.h"
#include "Game/Menu/Character.h"
#include "Game/Menu/CmnBg.h"
#include "PostFx/PostFxInterface.h"
#include "XG/MapWorld.h"
#include "render_pass_x64/XG/SingletonObj.h"
#include <string>
#undef AddJob  // winspool.h

__declspec(dllimport) void* operator new(unsigned __int64 size, const char* name, int line, const char* file);
__declspec(dllimport) void operator delete(void* p, const char* name, int line, const char* file);

namespace std {
extern template void vector<XG::Game::Menu::Character*>::_Tidy();
extern template void vector<XG::SingletonObjBase*>::_Tidy();
}

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
extern template class RENDERPASS_API Singleton<Game::Common::LightingInterface>;

namespace PostFx {
extern template void PostFxStateMgrYebis::GetState(PostFxState_Yebis&, unsigned int);
extern template void PostFxStateMgrYebis::UpdateState(const PostFxState_Yebis&, unsigned int);
}

namespace Game {
namespace Menu {

// GUESS: all names of the views. 0x141587e10, the camera of the menus.
class MainCamera {
public:
    void Start();                         // shares 0x14001f580, empty
    const Eva::EmCamera* GetCamera();     // shares 0x140098f00
    void Update(float delta);             // 0x140659510
};
extern MainCamera* g_141587e10;

// 0x14158ced8: the functions that draw the parts of the scene.
class MenuDraw {
public:
    void Finalize();                               // 0x14067f710
    void GetParam(MenuDrawParam& param) const;     // 0x14067f770
    void Initialize(const void* param);            // 0x14067f7e0
    void SetParam(const MenuDrawParam& param);     // 0x14067fa10
    void SetProcedures(const MenuSlotTable& procedures);  // 0x14067fa30
};
extern MenuDraw* g_14158ced8;

extern std::vector<MapWorld*> g_141587a58;  // the loaded stages
extern Common::MapShadowManager* g_141568248;
extern Common::SceneShaderParam* g_14157f5b8;

// The stage the menus light their figures with.
struct MenuStageName {
    const char* folder;  // "data/stage/"
    const char* file;    // "CHR"
    const char* name;    // "CHR"
};
extern const MenuStageName g_140fa7f78;

Main::Main()
    : m_unk20(0),
      m_unk24(0),
      m_unk28(0),
      m_unk2c(0),
      m_unk30(0),
      m_unk34(1),
      m_unk38(0),
      m_unk3c(0),
      m_unk40(0),
      m_has_saved48(0),
      m_bg_transparent4c(0),
      m_enable50(0),
      m_enable54(0),
      m_enable58(0),
      m_enable5c(0),
      m_bg_fill60(0),
      m_prev_camera68(nullptr),
      m_camera70(nullptr),
      m_singletons180(nullptr),
      m_chara_files188(1),
      m_unk5c8(0),
      m_callback5d0(nullptr),
      m_callback5d8(nullptr),
      m_sub5e0(nullptr),
      m_obj5e8(nullptr),
      m_listener5f0(nullptr),
      m_listener5f8(nullptr),
      m_vec600(Eva::EmMathConst::vZero),
      m_vec610(Eva::EmMathConst::vZero),
      m_offset_duration620(0.0f),
      m_offset_time624(0.0f),
      m_unk628(nullptr),
      m_sub630(nullptr),
      m_chara_files638(2),
      m_icon_textures658(nullptr),
      m_icons660(nullptr),
      m_unk668(nullptr),
      m_monitor(0) {
    m_vec5b0.reserve(10);
    if (m_sub5e0 == nullptr) {
        m_sub5e0 = new (nullptr, -1, nullptr) MenuSub5E0();
    }
}

Main::~Main() {
    if (m_sub5e0 != nullptr) {
        delete m_sub5e0;
        m_sub5e0 = nullptr;
    }

    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }

    if (m_obj5e8 != nullptr) {
        m_obj5e8->Finalize();
    }
    m_unk2c = 0;
    if (m_obj5e8 != nullptr) {
        delete m_obj5e8;
        m_obj5e8 = nullptr;
    }

    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr) {
            delete m_vec5b0[i];
            m_vec5b0[i] = nullptr;
        }
    }
    m_vec5b0.clear();

    CleanupBootAndCamera();

    if (m_icons660 != nullptr) {
        m_icons660->Uninstantiate();
    }
    m_icons660 = nullptr;

    if (m_icon_textures658 != nullptr) {
        m_icon_textures658->Uninstantiate();
    }
    m_icon_textures658 = nullptr;

    Battle::ReleaseCharacterFiles(&m_chara_files638);

    if (m_sub630 != nullptr) {
        delete m_sub630;
        m_sub630 = nullptr;
    }
}

void Main::DeleteCharacter(int entry) {
    const int index = FindCharacter(entry);
    if (index < 0) return;
    if (m_vec5b0[index] != nullptr) {
        delete m_vec5b0[index];
        m_vec5b0[index] = nullptr;
    }
    m_vec5b0[index] = nullptr;
    for (unsigned int i = 0; i < m_vec5b0.size(); ++i) {
        if (m_vec5b0[i] != nullptr) return;
    }
    m_vec5b0.clear();
}

void Main::DeleteCharacters() {
    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr) {
            delete m_vec5b0[i];
            m_vec5b0[i] = nullptr;
        }
    }
    m_vec5b0.clear();
}

void Main::DeleteBackground() {
    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }
    if (m_obj5e8 != nullptr) m_obj5e8->Finalize();
    m_unk2c = 0;
    if (m_obj5e8 != nullptr) {
        delete m_obj5e8;
        m_obj5e8 = nullptr;
    }
}

void Main::DeleteTitle() {
    if (m_unk628 != nullptr) {
        delete m_unk628;
        m_unk628 = nullptr;
    }
}

void Main::DeleteTtlTitle() {
    if (m_sub630 != nullptr) {
        delete m_sub630;
        m_sub630 = nullptr;
    }
}

Character* Main::GetCharacter(int index) {
    if (m_vec5b0.size() <= static_cast<unsigned int>(index)) return nullptr;
    return m_vec5b0[index];
}

int Main::GetCharacterNum() { return static_cast<int>(m_vec5b0.size()); }

CmnBg* Main::GetBackground() { return m_obj5e8; }

void Main::GetOffset(float* x, float* y, float* duration) {
    *x = m_vec610.x;
    *y = m_vec610.y;
    *duration = m_offset_duration620;
}

Eva::IEmSpriteContainer* Main::GetIcons() { return m_icons660; }

Eva::EmTextureContainer* Main::GetIconTextures() { return m_icon_textures658; }

MenuSub5E0* Main::GetTexts() { return m_sub5e0; }

TitleCmn* Main::GetTitle() { return m_unk628; }

TtlMenuCommonTitle* Main::GetTtlTitle() {
    if (m_sub630 != nullptr) return m_sub630->GetTitle();
    return nullptr;
}

void* Main::sub_140668cf0() {
    if (m_sub630 != nullptr) return m_sub630->sub_1408d4570();
    return nullptr;
}

const wchar_t* Main::GetTtlText(const wchar_t* key, int flags) {
    if (m_sub630 != nullptr) return m_sub630->GetText(key, flags);
    return nullptr;
}

void Main::CreateBackground() {
    if (m_obj5e8 == nullptr) m_obj5e8 = new (nullptr, -1, nullptr) CmnBg();
}

void Main::CreateTitle() {
    if (m_unk628 == nullptr) m_unk628 = new (nullptr, -1, nullptr) TitleCmn(1, 0);
}

void Main::CreateTtlTitle() {
    if (m_sub630 == nullptr) m_sub630 = new (nullptr, -1, nullptr) MenuSub630();
}

int Main::IsBackgroundPlaying() {
    if (m_obj5e8 == nullptr) return 0;
    return m_obj5e8->IsPlaying();
}

int Main::IsOffsetReached() { return m_offset_time624 / m_offset_duration620 >= 1.0f; }

int Main::GetUnk28() {
    MonitorLock lock(m_monitor);
    return m_unk28;
}

void Main::FinalizeBackground() {
    if (m_listener5f0 != nullptr) {
        Remove(m_listener5f0);
        m_listener5f0 = nullptr;
    }
    if (m_listener5f8 != nullptr) {
        Remove(m_listener5f8);
        m_listener5f8 = nullptr;
    }
    if (m_obj5e8 != nullptr) m_obj5e8->Finalize();
    m_unk2c = 0;
}

void Main::LoadBackground(int kind, int unk2c) {
    if (m_obj5e8->GetKind() == kind) return;
    m_unk2c = unk2c;
    m_obj5e8->Load(kind);
    AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x14)), this, &Main::WaitBackground, nullptr);
}

int Main::FindCharacter(int entry) {
    for (unsigned int i = 0; m_vec5b0.size() > i; ++i) {
        if (m_vec5b0[i] != nullptr && m_vec5b0[i]->GetEntry() == entry) return i;
    }
    return -1;
}

void Main::SetOffset(float x, float y, float frames) {
    if (m_offset_duration620 != 0.0f) {
        const float rate = m_offset_time624 / m_offset_duration620;
        Eva::EmVector ratio;
        ratio.v = _mm_set1_ps(rate < 1.0f ? rate : 1.0f);
        m_vec600 = ratio * (m_vec610 - m_vec600) + m_vec600;
    } else {
        m_vec600 = m_vec610;
    }
    m_vec610.x = x;
    m_vec610.y = y;
    m_offset_duration620 = Common::GetFrameDelta() * frames;
    m_offset_time624 = 0.0f;
    const Eva::EmVector offset = m_offset_duration620 == 0.0f ? m_vec610 : m_vec600;
    Singleton<Common::Scene>::GetInstancePtr()->SetProjectionOffset(offset.x, offset.y);
}

void Main::sub_140669800() {
    if (m_has_saved48 != 0 && m_unk24 != 0) StartScene();
}

void Main::UpdateTitle() {
    if (m_unk628 != nullptr) {
        const float delta = Common::GetFrameDelta();
        m_unk628->vf09(delta);
    }
}

void Main::UpdateTtlTitle() {
    if (m_sub630 != nullptr) m_sub630->Update(Common::GetFrameDelta());
}

void Main::DrawBackground(Job::HandlePrefix* job) {
    if (m_unk20 != 0) {
        int is_drawn;
        {
            MonitorLock lock(m_monitor);
            is_drawn = m_unk28;
        }
        if (is_drawn == 0) return;
    } else if (m_unk2c != 0) {
        return;
    }
    if (m_unk34 == 0) return;
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    m_obj5e8->Draw(context, nullptr);
    device->PopPriority();
}

void Main::UpdateBackground(Job::HandlePrefix*) { m_obj5e8->Update(Common::GetFrameDelta()); }

void Main::WaitBackground(Job::HandlePrefix* job) {
    if (m_obj5e8 == nullptr) {
        Remove(job);
        return;
    }
    if (!m_obj5e8->Setup()) return;
    m_obj5e8->Play();
    if (m_listener5f0 == nullptr) {
        m_listener5f0 = AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x14)), this, &Main::UpdateBackground, nullptr);
    }
    if (m_listener5f8 == nullptr) {
        m_listener5f8 = AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x17)), this, &Main::DrawBackground, nullptr);
    }
    Remove(job);
}

void Main::RequestIcons() {
    if (m_icons660 != nullptr || m_icon_textures658 != nullptr) return;
    Battle::SetCharacterFile(&m_chara_files638, 0, "data/ui/sprite/CHATICON.emb", 1, 0x80);
    Battle::SetCharacterFile(&m_chara_files638, 1, "data/ui/sprite/CHATICON.ems", 1, 0x80);
    Battle::RequestCharacterFiles(&m_chara_files638);
}

int Main::CreateIcons() {
    if (!Battle::AreCharacterFilesReady(&m_chara_files638)) return 0;
    if (m_icon_textures658 == nullptr) {
        m_icon_textures658 = Eva::EmTextureContainer::Instantiate(nullptr, -1, nullptr, nullptr);
        m_icon_textures658->Create(Battle::GetLoadedCharacterFile(&m_chara_files638, 0), 3, 0);
        Battle::ResetCharacterFile(&m_chara_files638, 0);
    }
    if (m_icons660 == nullptr) {
        m_icons660 = Eva::IEmSpriteContainer::Instantiate(
            nullptr, -1, nullptr, static_cast<const Eva::EMS_HEADER*>(Battle::GetLoadedCharacterFile(&m_chara_files638, 1)),
            m_icon_textures658);
    }
    return 1;
}

void Main::FinalizeScene() {
    if (m_unk30 == 0) return;
    m_unk30 = 0;
    Singleton<Common::Scene>::GetInstancePtr()->Finalize();
    m_scene_res.Clear();
    g_14158ced8->Finalize();
    g_14157f5b8->ClearBanks();
    Battle::ReleaseCharacterFiles(&m_chara_files188);
}

void Main::InitializeScene(const void* param) {
    std::string path = g_140fa7f78.folder;
    path += g_140fa7f78.name;
    path += "/";
    path += g_140fa7f78.file;
    path += ".spm";
    Battle::SetCharacterFile(&m_chara_files188, 0, path.c_str(), 1, 0x80);
    Battle::RequestCharacterFiles(&m_chara_files188);
    g_14158ced8->Initialize(param);
    Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
    scene->Initialize();
    scene->SetBgTransparent(0);
    Common::SceneResourceManager::LoadParameter resource;
    resource.type = Common::SceneResourceManager::TYPE_LIGHTING;
    m_scene_res.Request(resource);
    resource.type = Common::SceneResourceManager::TYPE_ENV_TOON;
    m_scene_res.Request(resource);
    resource.type = Common::SceneResourceManager::TYPE_OFF_ENV_TOON;
    m_scene_res.Request(resource);
    resource.type = Common::SceneResourceManager::TYPE_NOISE;
    m_scene_res.Request(resource);
}

void Main::DrawScene(Job::HandlePrefix*) {
    Eva::EmDraw* draw = Eva::EmDraw::GetInstance();
    Eva::EmGeDeviceContext* device = draw->GetContext(0)->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1b);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    MainCamera* camera = g_141587e10;
    Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
    scene->SetMainPrevCamera(camera->GetCamera());
    scene->SetMainCamera(camera->GetCamera());
    device->PushPriority();
    device->SetPrioritySubScene(0x18);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    scene->UpdateCamera();
    scene->PreRender();
    device->PopPriority();
    device->ApplyPriority();
    device->PushPriority();
    Common::GameRenderPass* render_pass = Common::GameRenderPass::GetInstancePtr();
    if (render_pass->NeedsRestart()) render_pass->Restart();
    render_pass->Execute();
    device->PopPriority();
    device->ApplyPriority();
    scene->PreRenderMain();
    device->PushPriority();
    device->SetPrioritySubScene(0x1a);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(2));
    device->ApplyPriority();
    scene->ClearMainScene();
    device->PopPriority();
    device->ApplyPriority();
    for (unsigned int i = 0; draw->GetContextNum() > i; ++i) {
        Eva::EmGeDeviceContext* other = draw->GetContext(i)->GetGeDeviceContext();
        other->SetZBufferState(1, 1);
        other->PopPriority();
    }
    MonitorLock lock(m_monitor);
    m_unk28 = 1;
}

void Main::UpdateScene(Job::HandlePrefix*) {
    const float delta = Common::GetFrameDelta();
    Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
    MainCamera* camera = g_141587e10;
    Common::MapShadowManager* shadows = g_141568248;
    Common::ShadowParam shadow;
    scene->GetShadowParam(shadow);
    shadows->Update(shadow);
    shadows->UpdateLight();
    scene->UpdateSystemTime(Common::GetFrameDelta());
    camera->Update(delta);
    Singleton<Common::LightingInterface>::GetInstancePtr()->Update();
    m_offset_time624 += delta;
    Eva::EmVector offset = m_vec610;
    if (m_offset_duration620 != 0.0f) {
        const float rate = m_offset_time624 / m_offset_duration620;
        Eva::EmVector ratio;
        ratio.v = _mm_set1_ps(rate < 1.0f ? rate : 1.0f);
        offset = ratio * (m_vec610 - m_vec600) + m_vec600;
    }
    Singleton<Common::Scene>::GetInstancePtr()->SetProjectionOffset(offset.x, offset.y);
}

void Main::DrawSceneEnd(Job::HandlePrefix*) { Singleton<Common::Scene>::GetInstancePtr()->PostRenderMain(); }

void Main::WaitScene(Job::HandlePrefix* job) {
    if (!Battle::AreCharacterFilesReady(&m_chara_files188)) return;
    m_scene_res.Update();
    if (m_scene_res.IsLoadCompleted()) {
        if (Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr()) {
            m_scene_res.SetUp(scene);
            m_scene_res.ReleaseFiles();
        }
    }
    if (!Singleton<Common::Scene>::GetInstancePtr()->IsInitCompleted()) return;
    m_unk24 = 1;
    if (m_has_saved48 == 0) StartScene();
    Remove(job);
}

void Main::StartScene() {
    Singleton<Common::Scene>::GetInstancePtr()->Start();
    if (m_has_saved48 == 0) {
        Common::SceneShaderParam* shader = g_14157f5b8;
        shader->Load(static_cast<const Common::SceneShaderParamFile*>(Battle::GetLoadedCharacterFile(&m_chara_files188, 0)), 0);
        shader->ClearBank(1);
        shader->ApplyToAll(0, -1, 0);
    }
    MenuDrawParam param;
    g_14158ced8->GetParam(param);
    param.m_unk14 = 0;
    param.m_unk18 = 0;
    param.m_unk28 = 0;
    g_14158ced8->SetParam(param);
    g_141587e10->Start();
    AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x14)), this, &Main::UpdateScene, nullptr);
    AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x15)), this, &Main::DrawScene, nullptr);
    AddJob(reinterpret_cast<Job::QueuePrefix*>(Common::JobManager::GetInstancePtr()->GetSection(0x18)), this, &Main::DrawSceneEnd, nullptr);
}

void Main::CleanupBootAndCamera() {
    if (m_unk20 == 0) return;
    Clear();
    m_listener5f0 = nullptr;
    m_listener5f8 = nullptr;
    {
        MonitorLock lock(m_monitor);
        m_unk28 = 0;
    }
    g_141587e10->Start();
    if (m_singletons180 != nullptr) {
        delete m_singletons180;
        m_singletons180 = nullptr;
    }
    if (m_has_saved48 != 0) {
        Common::Scene* scene = Singleton<Common::Scene>::GetInstancePtr();
        scene->SetMainPrevCamera(m_prev_camera68);
        scene->SetMainCamera(m_camera70);
        scene->SetBgTransparent(m_bg_transparent4c);
        Common::BgFillParam fill;
        scene->GetBgFill(fill);
        fill.enable = m_bg_fill60;
        scene->SetBgFill(fill);
        if (PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr()) {
            PostFx::PostFxState_Yebis state;
            states->GetState(state, 0);
            state.enables[0] = m_enable50 != 0;
            state.enables[7] = m_enable54 != 0;
            state.enables[2] = m_enable58 != 0;
            state.enables[0xe] = m_enable5c != 0;
            states->UpdateState(state, 0);
        }
        MenuDraw* parts = g_14158ced8;
        parts->SetProcedures(m_slotse0);
        parts->SetParam(m_draw_param78);
    } else {
        Afx::IFramework* framework = Afx::IFramework::GetInstance();
        Color color;
        color.r = 0;
        color.g = 0;
        color.b = 0;
        color.a = 0xff;
        framework->SetClearColor(color);
        Singleton<Common::Scene>::GetInstancePtr()->FinalizeLight();
        m_unk30 = 1;
        if (m_unk668 != nullptr) {
            Common::JobManager::GetInstancePtr()->SetCallback(9, nullptr);
            Common::JobManager::GetInstancePtr()->SetCallback(10, nullptr);
            if (m_callback5d0 != nullptr) {
                delete m_callback5d0;
                m_callback5d0 = nullptr;
            }
            if (m_callback5d8 != nullptr) {
                delete m_callback5d8;
                m_callback5d8 = nullptr;
            }
            if (static_cast<int>(g_141587a58.size()) > 0 && g_141587a58[0] != nullptr) MapWorld::Destroy(0, 0);
            if (m_unk668 != nullptr) {
                delete m_unk668;
                m_unk668 = nullptr;
            }
        }
    }
    m_unk20 = 0;
    m_unk24 = 0;
    if (m_offset_duration620 != 0.0f) {
        const float rate = m_offset_time624 / m_offset_duration620;
        Eva::EmVector ratio;
        ratio.v = _mm_set1_ps(rate < 1.0f ? rate : 1.0f);
        m_vec600 = ratio * (m_vec610 - m_vec600) + m_vec600;
    } else {
        m_vec600 = m_vec610;
    }
    m_vec610.x = 0.0f;
    m_vec610.y = 0.0f;
    m_offset_duration620 = Common::GetFrameDelta() * 0.0f;
    m_offset_time624 = 0.0f;
    const Eva::EmVector offset = m_offset_duration620 == 0.0f ? m_vec610 : m_vec600;
    Singleton<Common::Scene>::GetInstancePtr()->SetProjectionOffset(offset.x, offset.y);
    Singleton<Common::Scene>::GetInstancePtr()->SetProjectionOffset(m_vec610.x, m_vec610.y);
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
