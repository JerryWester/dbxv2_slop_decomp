#include "Game/Menu/OggyBase.h"

#include "Game/Lobby/FesTVManager.h"

#include "Eva/EmCanvas.h"
#include "Eva/EmDrawUtil.h"
#include "Eva/EmSampler.h"
#include "Eva/EmShader.h"
#include "Eva/EmTexture.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/Scene.h"
#include "Game/Common/SubSceneProcedureManager.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Menu/FesTVHUD.h"
#include "RenderPass/RenderPass.h"

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;

namespace Game {
namespace Menu {
// The movie on the screen; only what this file uses. RTTI: XG::Game::Menu::FesTV.
class FesTV : public Common::OggyBase {
public:
    FesTV();                    // 0x14052add0
    virtual ~FesTV() override;  // ??_G 0x14052b080
    virtual void vf09(float elapsed) override;
    virtual void vf11(Eva::EmDrawContext* context) override;

    void sub_14052b280(Lobby::FesTVData52b280* data);
    void sub_14052b330(Lobby::FesTVData52b330* data);
    void sub_14052b3a0(Lobby::FesTVData52b3a0* data);

private:
    unsigned char m_unk1b0[0x390 - 0x1b0];
};
static_assert(sizeof(FesTV) == 0x390, "allocation size");
}  // namespace Menu

// The battle; only the stage, as in Battle::Core::MainSystem.
struct FesTVBattle {
    unsigned char m_unk0[0x6f20];
    int m_stage6f20;
};
extern FesTVBattle* g_1415681c0;
extern Common::SubSceneProcedureManager* g_1415681d8;
extern void* dat_141585208;             // the CMap of the lobby
extern const char* g_1414b83d8;         // "data/ui/texture/illust_496.emb"

namespace Lobby {
namespace {

// GUESS: names. Data and size of an archive entry; the archive is asked for its entries when they
// are not passed in.
inline const void* GetEntryData(const Eva::EMB_HEADER* archive, const Eva::EMB_ENTRY* entries, int index) {
    if (index < 0 || index >= archive->count) {
        return nullptr;
    }
    if (entries == nullptr) {
        entries = archive->GetEntries();
    }
    const Eva::EMB_ENTRY* entry = &entries[index];
    if (entry->offset == 0) {
        return nullptr;
    }
    return reinterpret_cast<const char*>(entry) + entry->offset;
}

inline unsigned int GetEntrySize(const Eva::EMB_HEADER* archive, const Eva::EMB_ENTRY* entries, int index) {
    if (index < 0 || index >= archive->count) {
        return 0;
    }
    if (entries == nullptr) {
        entries = archive->GetEntries();
    }
    return entries[index].size;
}

}  // namespace

// The drawing procedure of the sub scene 0x13.
static void DrawProcedure(Eva::EmDrawContext* context) {
    FesTVManager::DrawPicture(0, context);
}

FesTVManager::FesTVManager()
    : m_movie48(nullptr), m_hud50(nullptr), m_files70(1), m_picture90(nullptr), m_sampler98(-1),
      m_conditionA0(nullptr), m_use_hudB8(0) {
    SetProc(&FesTVManager::ProcWaitPlace);
}

FesTVManager::~FesTVManager() { ProcRelease(); }

void FesTVManager::DrawPicture(int, Eva::EmDrawContext* context) {
    FesTVManager* self = GetInstancePtr();
    if (!self->IsScreenMap() && !self->IsScreenStage()) {
        return;
    }
    if (self->m_movie48 != nullptr || self->m_picture90 == nullptr || self->m_sampler98 == -1) {
        return;
    }
    Common::GameRenderPass* pass = Common::GameRenderPass::GetInstancePtr();
    if (pass == nullptr) {
        return;
    }
    Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance();
    if (portfolio == nullptr) {
        return;
    }
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    context->GetGeDevice();
    const unsigned int target = pass->GetTextureHandle(static_cast<Common::CanvasId>(6));
    portfolio->SetRenderTarget(context, 0, target);
    unsigned int width;
    unsigned int height;
    portfolio->GetCanvas(target)->GetPixelSizeTex(width, height);
    device->ApplyRenderTarget();
    Eva::EmViewportRange viewport;
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = width;
    viewport.height = height;
    viewport.min_z = 0.0f;
    viewport.max_z = 1.0f;
    device->SetViewport(viewport);
    Eva::EmDrawUtil::SetShader(context, static_cast<Eva::EmDUtilVertexType>(2));
    self->m_picture90->SetTexture(context, 0);
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        pool->SetSampler(context, static_cast<GE::ShaderStage>(4), 0, self->m_sampler98);
    }
    float screen_width;
    float screen_height;
    float quad_width;
    float quad_height;
    RenderPass::PostParam post;
    post.mode = portfolio->GetCanvas(target)->GetCanvasMode();
    post.width = post.target_width = static_cast<float>(width);
    post.height = post.target_height = static_cast<float>(height);
    RenderPass::GetScreenSizeByMode(screen_width, screen_height, quad_width, quad_height, &post);
    RenderPass::DrawRectangleBase(context, screen_width, screen_height, quad_width, quad_height, 0.0f, 0.0f);
}

void FesTVManager::Draw(Eva::EmDrawContext* context) {
    if (m_conditionA0 != nullptr && (this->*m_conditionA0)()) {
        if (m_movie48 != nullptr) {
            m_movie48->vf11(context);
        }
        if (m_hud50 != nullptr) {
            m_hud50->Draw(context);
        }
    }
}

int FesTVManager::IsScreenMap() {
    if (CMapAdaptor::HasInstance() && dat_141585208 != nullptr) {
        const int map_id = CMapAdaptor::GetInstance()->sub_1403b2b70();
        if (map_id >= 13 && map_id <= 15) {
            return 1;
        }
    }
    return 0;
}

int FesTVManager::CanZoom() {
    if (m_hud50 == nullptr) {
        return 0;
    }
    return m_hud50->CanZoom();
}

int FesTVManager::IsScreenStage() { return g_1415681c0 != nullptr && g_1415681c0->m_stage6f20 == 0x40; }

void FesTVManager::Release() { ProcRelease(); }

void FesTVManager::Restart() { SetProc(&FesTVManager::ProcRelease); }

void FesTVManager::Start(FesTVData52b330* data58, FesTVData52b3a0* data60, FesTVData52b280* data68, int use_hud) {
    m_data58.reset(data58);
    m_data60.reset(data60);
    m_data68.reset(data68);
    m_use_hudB8 = use_hud;
    SetProc(&FesTVManager::ProcRelease);
}

void FesTVManager::Update() { sub_1404115d0(); }

void FesTVManager::ProcCreateMovie() {
    if (m_movie48 != nullptr) {
        delete m_movie48;
        m_movie48 = nullptr;
    }
    m_movie48 = XG_NEW Menu::FesTV();
    if (m_data58) {
        m_movie48->sub_14052b330(m_data58.get());
        m_data58.reset();
    } else if (m_data60) {
        m_movie48->sub_14052b3a0(m_data60.get());
        m_data60.reset();
    } else if (m_data68) {
        m_movie48->sub_14052b280(m_data68.get());
        m_data68.reset();
    } else {
        if (m_movie48 != nullptr) {
            delete m_movie48;
            m_movie48 = nullptr;
        }
        SetProc(&FesTVManager::ProcLoadPicture);
    }
    // Also reached without data; ProcLoadPicture, set just above, does not run then.
    SetProc(&FesTVManager::ProcShow);
}

void FesTVManager::ProcCreateHud() {
    if (m_hud50 != nullptr) {
        delete m_hud50;
        m_hud50 = nullptr;
    }
    if (m_use_hudB8) {
        m_hud50 = XG_NEW Menu::FesTVHUD();
    }
    if (m_data58 || m_data60 || m_data68) {
        SetProc(&FesTVManager::ProcCreateMovie);
    } else {
        SetProc(&FesTVManager::ProcLoadPicture);
    }
}

void FesTVManager::ProcRelease() {
    m_conditionA0 = nullptr;
    Battle::ClearCharacterFiles(&m_files70);
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool != nullptr) {
        pool->SafeRemove(m_sampler98);
    }
    if (m_picture90 != nullptr) {
        m_picture90->Uninstantiate();
        m_picture90 = nullptr;
    }
    if (m_movie48 != nullptr) {
        delete m_movie48;
        m_movie48 = nullptr;
    }
    if (m_hud50 != nullptr) {
        delete m_hud50;
        m_hud50 = nullptr;
    }
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene != nullptr) {
        scene->EnableLargeSceneTexture(0);
        scene->SetLargeSceneType(static_cast<Common::Scene::LargeSceneType>(0));
    }
    if (g_1415681d8 != nullptr) {
        g_1415681d8->Set(0x13, nullptr);
    }
    SetProc(&FesTVManager::ProcWaitPlace);
}

void FesTVManager::ProcLoadPicture() {
    Battle::SetCharacterFile(&m_files70, 0, g_1414b83d8, 0, 0x80);
    Battle::RequestCharacterFiles(&m_files70);
    SetProc(&FesTVManager::ProcMakePicture);
}

void FesTVManager::ProcMakePicture() {
    if (!Battle::AreCharacterFilesReady(&m_files70)) {
        return;
    }
    Eva::EmSamplerMemoryPool* pool = Eva::EmSamplerMemoryPool::GetInstance();
    if (pool == nullptr) {
        return;
    }
    pool->SafeRemove(m_sampler98);
    if (m_picture90 != nullptr) {
        m_picture90->Uninstantiate();
        m_picture90 = nullptr;
    }
    const Eva::EMB_HEADER* archive =
        static_cast<const Eva::EMB_HEADER*>(Battle::GetLoadedCharacterFile(&m_files70, 0));
    if (archive != nullptr) {
        const Eva::EMB_ENTRY* entries = archive->GetEntries();
        const unsigned int count = archive->count;
        for (unsigned int i = 0; i < count; ++i) {
            Eva::EmTextureDesc desc;
            desc.data = GetEntryData(archive, entries, i);
            desc.size = GetEntrySize(archive, entries, i);
            desc.flags = 3;
            Eva::EmTexture* texture = Eva::EmTexture::Instantiate(desc);
            if (texture != nullptr) {
                m_picture90 = texture;
            }
        }
        Battle::ResetCharacterFile(&m_files70, 0);
    }
    GE::SamplerCreationDesc desc;
    desc.address_u = 1;
    desc.address_v = 1;
    desc.filter_min = 2;
    desc.filter_mag = 2;
    desc.filter_mip = 2;
    m_sampler98 = pool->CreateAddSampler(desc);
    SetProc(&FesTVManager::ProcSetPicture);
}

void FesTVManager::ProcShow() {
    Common::Scene* scene = Common::Scene::GetInstancePtr();
    if (scene != nullptr) {
        scene->SetLargeSceneType(static_cast<Common::Scene::LargeSceneType>(2));
        scene->EnableLargeSceneTexture(1);
    }
    SetProc(&FesTVManager::ProcRun);
}

void FesTVManager::ProcSetPicture() {
    if (g_1415681d8 != nullptr) {
        g_1415681d8->Set(0x13, &DrawProcedure);
    }
    SetProc(&FesTVManager::ProcShow);
}

void FesTVManager::ProcRun() {
    if (m_conditionA0 == nullptr) {
        return;
    }
    if (!(this->*m_conditionA0)()) {
        SetProc(&FesTVManager::ProcRelease);
        return;
    }
    const float elapsed = Common::GetFrameDelta();
    if (m_movie48 != nullptr) {
        m_movie48->vf09(elapsed);
    }
    if (m_hud50 != nullptr) {
        m_hud50->Update(elapsed);
    }
}

void FesTVManager::ProcWaitPlace() {
    if (IsScreenMap()) {
        m_conditionA0 = &FesTVManager::IsScreenMap;
    } else if (IsScreenStage()) {
        m_conditionA0 = &FesTVManager::IsScreenStage;
    } else {
        return;
    }
    SetProc(&FesTVManager::ProcCreateHud);
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
