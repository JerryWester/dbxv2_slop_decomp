#include "Game/Quest/QuestObject.h"

#include <string.h>

#include "XG/Heap.h"
#include "Eva/EmDrawContext.h"
#include "Game/Common/FrameTiming.h"
#include "Game/Common/GameRenderPass.h"
#include "Game/Common/JobManager.h"
#include "Job/Functor.h"

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

namespace XG {
namespace Game {
namespace Quest {

namespace {

// GUESS: the battle system (dat_1415681c0) as the subscene jobs see it.
struct QobBattleSystem {
    unsigned char m_unknown0000[0x6f28];
    int m_hidden6f28;
};

}  // namespace

extern QobBattleSystem* g_1415681c0;

QuestObject::QuestObject() : m_flags50(0), m_child58(nullptr), m_unk80(0), m_state84(0) {
    memset(m_jobs20, 0, sizeof(m_jobs20));
}

inline void QuestObject::Release() {
    if (m_child58) {
        delete m_child58;
        m_child58 = nullptr;
    }
    for (int i = 0; i < 6; ++i) {
        Job::HandlePrefix* job = m_jobs20[i];
        if (job) {
            job->Detach();
            m_jobs.remove(job);
            m_jobs20[i] = nullptr;
        }
    }
}

inline QuestObject::~QuestObject() { QuestObject::Release(); }

int QuestObject::TestFlags(int flags) { return (m_flags50 & flags) != 0; }

void QuestObject::Create() {
    m_position60.Set(0.0f, 0.0f, 0.0f, 1.0f);
    m_axis70 = Eva::EmMathConst::vX;
    m_child58 = XG_NEW QuestHudObject;
    if (m_child58) {
        m_child58->m_unk1e8 = 0;
        m_child58->m_owner1f0 = this;
    }
    m_state84 = 0;
}

int QuestObject::IsChildFlag2() {
    if (!m_child58) {
        return 0;
    }
    return (m_child58->m_flags1ec >> 2) & 1;
}

void QuestObject::SetFlags(int flags, int enable) {
    if (enable) {
        m_flags50 |= flags;
    } else {
        m_flags50 &= ~flags;
    }
}

void QuestObject::SetState(int state) { m_state84 = state; }

void QuestObject::RegisterDrawJob(int section) {
    if (!m_jobs20[2]) {
        m_jobs20[2] = RegisterJob(reinterpret_cast<Job::QueuePrefix*>(
                                  Common::JobManager::GetInstancePtr()->GetSection(section)),
                              this, &QuestObject::DrawJob, this);
    }
}

void QuestObject::RegisterSubScene21Job(int section) {
    if (!m_jobs20[3]) {
        m_jobs20[3] = RegisterJob(reinterpret_cast<Job::QueuePrefix*>(
                                  Common::JobManager::GetInstancePtr()->GetSection(section)),
                              this, &QuestObject::SubScene21Job, this);
    }
}

void QuestObject::RegisterSubScene1Job(int section) {
    if (!m_jobs20[4]) {
        m_jobs20[4] = RegisterJob(reinterpret_cast<Job::QueuePrefix*>(
                                  Common::JobManager::GetInstancePtr()->GetSection(section)),
                              this, &QuestObject::SubScene1Job, this);
    }
}

void QuestObject::RegisterSubScene7Job(int section) {
    if (!m_jobs20[5]) {
        m_jobs20[5] = RegisterJob(reinterpret_cast<Job::QueuePrefix*>(
                                  Common::JobManager::GetInstancePtr()->GetSection(section)),
                              this, &QuestObject::SubScene7Job, this);
    }
}

void QuestObject::RegisterUpdateJob(int section) {
    if (!m_jobs20[1]) {
        m_jobs20[1] = RegisterJob(reinterpret_cast<Job::QueuePrefix*>(
                                  Common::JobManager::GetInstancePtr()->GetSection(section)),
                              this, &QuestObject::UpdateJob, this);
    }
}

void QuestObject::DrawJob(Job::HandlePrefix* job) {
    QuestObject* target = static_cast<QuestObject*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPrioritySubScene(0x1c);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(0));
    device->SetPriorityUser(3);
    device->ApplyPriority();
    if (TestFlags(0x10000000) && TestFlags(0x20000000)) {
        target->Draw(context);
    }
    device->PopPriority();
}

void QuestObject::UpdateJob(Job::HandlePrefix* job) {
    QuestObject* target = static_cast<QuestObject*>(job->GetTarget());
    if (!target) {
        return;
    }
    float elapsed = Common::GetFrameDelta();
    if (target->TestFlags(0x10000000)) {
        target->Update(elapsed);
    }
}

void QuestObject::CallDrawSubScene7(Eva::EmDrawContext* ctx, void* user) {
    if (user) {
        static_cast<QuestObject*>(user)->DrawSubScene7(ctx);
    }
}

void QuestObject::SubScene1Job(Job::HandlePrefix* job) {
    QuestObject* target = static_cast<QuestObject*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Common::GameRenderPass* renderPass = Common::GameRenderPass::GetInstancePtr();
    if (renderPass && g_1415681c0 && !g_1415681c0->m_hidden6f28) {
        renderPass->CallRenderPassSubSceneProcedure(
            context, static_cast<Common::RenderPassSubSceneId>(1), &QuestObject::CallDrawSubScene1, target);
    }
}

void QuestObject::SubScene21Job(Job::HandlePrefix* job) {
    QuestObject* target = static_cast<QuestObject*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Common::GameRenderPass* renderPass = Common::GameRenderPass::GetInstancePtr();
    if (renderPass && g_1415681c0 && !g_1415681c0->m_hidden6f28) {
        renderPass->CallRenderPassSubSceneProcedure(
            context, static_cast<Common::RenderPassSubSceneId>(0x15), &QuestObject::CallDrawSubScene1, target);
    }
}

void QuestObject::SubScene7Job(Job::HandlePrefix* job) {
    QuestObject* target = static_cast<QuestObject*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context = Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Common::GameRenderPass* renderPass = Common::GameRenderPass::GetInstancePtr();
    if (renderPass && g_1415681c0 && !g_1415681c0->m_hidden6f28) {
        renderPass->CallRenderPassSubSceneProcedure(
            context, static_cast<Common::RenderPassSubSceneId>(7), &QuestObject::CallDrawSubScene7, target);
    }
}

void QuestObject::CallDrawSubScene1(Eva::EmDrawContext* ctx, void* user) {
    if (user) {
        static_cast<QuestObject*>(user)->DrawSubScene1(ctx);
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
