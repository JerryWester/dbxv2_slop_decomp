#include "Game/Menu/LoadVs.h"
#include "Game/Common/GameRenderPass.h"
#include "Eva/EmCanvas.h"
#include "Eva/EmTexture.h"
#include "Eva/EmDrawContext.h"
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/CmnBg.h"
#include "Game/Common/Chara.h"
#include "Game/Common/OggyBaseJob.h"
#include "Afx/IFramework.h"
#include <vector>

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

namespace {
// Same external texture service contract FesReceptionState uses: slot 17
// looks up an entry by id, whose slot 0 releases it.
struct TextureServiceResult {
    struct Interface { void (*release)(TextureServiceResult* self, int value); };
    const Interface* table;
};
struct TextureServicePrefix {
    struct Interface {
        void* unknown_slots[17];
        TextureServiceResult* (*lookup)(TextureServicePrefix* self, int id);
    };
    const Interface* table;
};
}  // namespace

namespace XG {
namespace Game {
namespace Menu {

void* sub_140790710();

// GUESS: names. Same global menu service RoomControl calls (dat_1415681d0).
struct LoadVsMenuMain {
    void Func668700();  // sub_140668700
    CmnBg* GetCmnBg();  // sub_140668c60
};
extern LoadVsMenuMain* g_1415681d0;

// GUESS: names. Global pointer table (dat_141587a58); entry 30 gates the
// sub_140348520(30, 0) call.
extern std::vector<void*> g_141587a58;
void sub_140348520(int index, int value);

extern LoadVsSystem* g_1415681c0;  // dat_1415681c0

struct LoadJobManager;
Job::QueuePrefix* sub_1402c8c40(LoadJobManager* manager, int section);
extern LoadJobManager* g_141568168;

LoadVs::~LoadVs() {
    m_sampler.Finalize();
    Battle::ReleaseCharacterFiles(&m_chara_files);
    ReleaseParts();

    if (m_buf210 != nullptr) {
        XG::HeapFree(m_buf210);
        m_buf210 = nullptr;
    }
    if (m_buf218 != nullptr) {
        XG::HeapFree(m_buf218);
        m_buf218 = nullptr;
    }

    g_1415681d0->Func668700();

    if (static_cast<int>(g_141587a58.size()) > 30 && g_141587a58[30] != nullptr && m_flag10b0 != 0) {
        sub_140348520(30, 0);
    }

    if (m_child10a8 != nullptr) {
        delete m_child10a8;
        m_child10a8 = nullptr;
    }
    if (m_child10a0 != nullptr) {
        delete m_child10a0;
        m_child10a0 = nullptr;
    }

    Common::GameRenderPass::GetInstancePtr()->FinalizeMenuLoadVS();

    auto* service = static_cast<TextureServicePrefix*>(sub_140790710());
    auto* result = service->table->lookup(service, 4);
    result->table->release(result, 0);

    if (Eva::EmCanvasPortfolio* portfolio = Eva::EmCanvasPortfolio::GetInstance()) {
        for (int i = 0; i < 6; ++i) {
            if (m_canvas_ids[i] != 0xffffffffu) {
                if (Eva::EmCanvas* canvas = portfolio->GetCanvas(m_canvas_ids[i])) {
                    canvas->SetNoResize(0);
                }
            }
        }
    }

    for (int i = 0; i < sizeof(m_textures) / sizeof(m_textures[0]); ++i) {
        if (m_textures[i] != nullptr) {
            m_textures[i]->Uninstantiate();
        }
    }
}

void LoadVs::StartJobs() {
    m_jobs[0] = RegisterJob(sub_1402c8c40(g_141568168, 2), this, &LoadVs::PrepareJob, nullptr);
    m_jobs[1] = RegisterJob(sub_1402c8c40(g_141568168, 14), this, &LoadVs::EmptyJob, nullptr);
    m_jobs[2] = RegisterJob(sub_1402c8c40(g_141568168, 18), this, &LoadVs::LightingJob, nullptr);
    m_jobs[3] = RegisterJob(sub_1402c8c40(g_141568168, 21), this, &LoadVs::SceneJob, nullptr);
    for (int i = 0; i < kPlayerCount; ++i) {
        if (m_players[i] == nullptr) {
            continue;
        }
        m_draw_players[i] = i;
        m_update_players[i].player = i;
        m_update_players[i].unknown04 = 0;
        Job::Functor<LoadVs>::Callback update_callback = &LoadVs::PlayerUpdateJob;
        Job::QueuePrefix* update_queue = sub_1402c8c40(g_141568168, 20);
        void* update_job = update_queue->Submit(XG_NEW Job::Functor<LoadVs>(this, update_callback), &m_update_players[i]);
        if (update_job != nullptr) {
            m_list08.push_back(update_job);
        }
        m_update_jobs[i] = static_cast<Job::HandlePrefix*>(update_job);
        Job::Functor<LoadVs>::Callback draw_callback = &LoadVs::PlayerDrawJob;
        Job::QueuePrefix* draw_queue = sub_1402c8c40(g_141568168, 23);
        void* draw_job = draw_queue->Submit(XG_NEW Job::Functor<LoadVs>(this, draw_callback), &m_draw_players[i]);
        if (draw_job != nullptr) {
            m_list08.push_back(draw_job);
        }
        m_draw_jobs[i] = static_cast<Job::HandlePrefix*>(draw_job);
    }
    m_jobs[4] = RegisterJob(sub_1402c8c40(g_141568168, 24), this, &LoadVs::FinishJob, nullptr);
}

void LoadVs::ReleaseParts() {
    for (int i = 0; i < kPlayerCount; ++i) {
        if (m_players[i] != nullptr) {
            delete m_players[i];
            m_players[i] = nullptr;
        }
        Job::HandlePrefix* job = m_update_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_update_jobs[i] = nullptr;
        }
        job = m_draw_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_draw_jobs[i] = nullptr;
        }
    }
    for (int i = 0; i < kJobCount; ++i) {
        Job::HandlePrefix* job = m_jobs[i];
        if (job != nullptr) {
            job->Detach();
            m_list08.remove(job);
            m_jobs[i] = nullptr;
        }
    }
}

void LoadVs::DrawPlayers(Eva::EmDrawContext* context) {
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    const unsigned int canvas = Common::GameRenderPass::GetInstancePtr()->GetMenuLoadVSConfig().c14;
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(27);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->ApplyPriority();
    device->ResetRenderTarget();
    device->ApplyRenderTarget();
    CmnBg* background = g_1415681d0->GetCmnBg();
    if (background != nullptr) {
        Eva::EmViewportRange saved;
        saved.x = 0;
        saved.y = 0;
        saved.width = 0;
        saved.height = 0;
        saved.min_z = 0.0f;
        saved.max_z = 0.0f;
        device->GetViewport(saved);
        const Afx::ScreenInfo* screen = Afx::IFramework::GetInstance()->DoGetScreenInfo(0);
        Eva::EmViewportRange viewport;
        viewport.x = 0;
        viewport.y = 0;
        viewport.width = 0;
        viewport.height = 0;
        viewport.min_z = 0.0f;
        viewport.max_z = 0.0f;
        RenderPass::MakeDefaultViewport(viewport, screen->viewport_x, screen->viewport_y, screen->viewport_width,
                                        screen->viewport_height);
        device->SetViewport(viewport);
        background->Draw(context, nullptr);
        device->SetViewport(saved);
    }
    OggyBase::vf11(context);
    if (m_statef00 >= 7) {
        for (int i = 0; i < kPlayerCount; ++i) {
            if (m_canvas_ids[i] == 0xffffffffu && m_players[i] != nullptr) {
                m_canvas_ids[i] = canvas;
            }
        }
    }
    device->PopPriority();
}

void LoadVs::vf17(const OggyEventPrefix* event) {
    if (event->value_count >= 1 && event->value_type == 4 && static_cast<int>(event->first_number) == 0) {
        g_1415681c0->m_flags24 |= 0x800;
        for (int i = 0; i < 6; ++i) {
            if (m_players[i] != nullptr) m_players[i]->vf34(nullptr);
        }
        if (static_cast<int>(g_141587a58.size()) > 30 && g_141587a58[30] != nullptr && m_flag10b0 != 0) {
            sub_140348520(30, 0);
            m_flag10b0 = 0;
        }
        m_statef00 = 10;
    }
}

void LoadVs::vf20(Eva::EmDrawContext* context) {
    DrawPlayers(context);
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->ApplyPriority();
    if (m_child10a0 != nullptr) {
        device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
        m_child10a0->vf11(context);
    }
    device->PopPriority();
}

void LoadVs::vf21() {
    Load::vf21();
    if (m_child10a0 != nullptr) m_child10a0->vf21();
}

int LoadVs::vf22() {
    if (Load::vf22()) {
        if (m_child10a0 == nullptr || m_child10a0->vf22()) return 1;
    }
    return 0;
}

}  // namespace Menu
}  // namespace Game
}  // namespace XG
