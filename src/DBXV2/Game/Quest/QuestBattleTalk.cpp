#include "XG/Heap.h"
#include "Game/Quest/QuestBattleTalk.h"
#include "Eva/EmDrawContext.h"
#include "Job/Functor.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Quest {

class RenderOverlayMgr {
public:
    virtual void vf00(); virtual void vf01(); virtual void vf02(); virtual void vf03();
    virtual void vf04(); virtual void vf05(); virtual void vf06(); virtual void vf07();
    virtual void vf08(); virtual void vf09(); virtual void vf10(); virtual void vf11();
    virtual void vf12(); virtual void vf13(); virtual void vf14(); virtual void vf15();
    virtual void vf16(); virtual void vf17(); virtual void vf18(); virtual void vf19();
    virtual void vf20(); virtual void vf21(); virtual void vf22(); virtual void vf23();
    virtual void vf24(); virtual void vf25(); virtual void vf26(); virtual void vf27();
    virtual void vf28(); virtual void vf29(); virtual void vf30(); virtual void vf31();
    virtual void vf32(); virtual void vf33(); virtual void vf34(); virtual void vf35();
    virtual void BeginOverlay(const GE::DeviceWin32Dx11* dev);  // [36] +0x120
    virtual void EndOverlay(const GE::DeviceWin32Dx11* dev);    // [37] +0x128
};

extern "C" RenderOverlayMgr* sub_140790710();
extern "C" void sub_1407be9a0(BattleTalkPanel* panel, Eva::EmDrawContext* ctx);

// GUESS: names; implementations external.
extern void* g_141568168;                    // job manager
extern unsigned char* g_1415681b8;           // battle system
Job::QueuePrefix* sub_1402c8c40(void* manager, int index);
void sub_140801350(void* object, int first, int second, int third, int fourth);
int sub_14081afb0(void* object, int id);
void sub_140183ff0(const char* format, ...);  // debug print

inline void QuestBattleTalk::vf04() {
    Common::OggyBase::vf04();
    if (m_panel) {
        delete m_panel;
        m_panel = nullptr;
    }
    Job::HandlePrefix* job = m_job1f0;
    if (job) {
        job->Detach();
        m_list08.remove(job);
        m_job1f0 = nullptr;
    }
    m_vec248.clear();
    m_vec260.clear();
    m_vec278.clear();
}

QuestBattleTalk::~QuestBattleTalk() {
    QuestBattleTalk::vf04();
}

void QuestBattleTalk::vf11(Eva::EmDrawContext* ctx) {
    Menu::OggyBase::vf11(ctx);
    sub_140790710()->BeginOverlay(ctx->GetGeDevice());
    sub_1407be9a0(m_panel, ctx);
    sub_140790710()->EndOverlay(ctx->GetGeDevice());
}

void QuestBattleTalk::vf02(void* job_arg) {
    auto* job = static_cast<Job::HandlePrefix*>(job_arg);
    Common::OggyBase* target = static_cast<Common::OggyBase*>(job->GetTarget());
    if (!target) {
        return;
    }
    Eva::EmDrawContext* context =
        Eva::EmDraw::GetInstance()->GetContext(job->GetContextId());
    Eva::EmGeDeviceContext* device = context->GetGeDeviceContext();
    device->PushPriority();
    device->SetPriorityScene(static_cast<Eva::EmPriorityScene>(3));
    device->SetPrioritySubScene(43);
    device->SetPriorityPass(static_cast<Eva::EmPriorityPass>(13));
    device->SetPriorityUser(m_priority290);
    device->ApplyPriority();
    target->vf11(context);
    device->PopPriority();
}

inline void QuestBattleTalk::vf03() {
    Common::OggyBase::vf03();
    m_vec248.clear();
    m_vec260.clear();
    m_vec278.clear();
    m_panel = XG_NEW BattleTalkPanel();
    m_panel->Reset();
    sub_1402c75d0(2);
    // The draw callback is the virtual vf02 (through a vcall thunk); Functor's
    // callback type names the job parameter as a HandlePrefix*.
    Job::Functor<QuestBattleTalk>::Callback callback =
        reinterpret_cast<Job::Functor<QuestBattleTalk>::Callback>(&QuestBattleTalk::vf02);
    Job::QueuePrefix* queue = sub_1402c8c40(g_141568168, 0x17);
    Job::IFunctor* functor = XG_NEW Job::Functor<QuestBattleTalk>(this, callback);
    void* job = queue->Submit(functor, this);
    if (job) m_list08.push_back(job);
    m_job1f0 = static_cast<Job::HandlePrefix*>(job);
    m_unk234 = -1;
    m_unk238 = -1;
    m_unk228 = -1;
}

QuestBattleTalk::QuestBattleTalk()
    : OggyBaseSe(2, 10), m_unk1f8(nullptr), m_unk200(1), m_state204(-1), m_state208(-1),
      m_panel(nullptr), m_flags218(0), m_unk21c(0), m_unk220(0), m_unk224(-1), m_unk228(-1),
      m_unk22c(-1), m_unk230(-1), m_unk234(-1), m_unk238(-1), m_unk23c(-1), m_timer240(0),
      m_priority290(0x6f), m_monitor(0) {
    m_job1f0 = nullptr;
    QuestBattleTalk::vf03();
}

void QuestBattleTalk::vf09(float elapsed) {
    if (!m_panel->IsReady()) {
        return;
    }
    unsigned char* system = g_1415681b8;
    {
        MonitorLock lock(m_monitor);
        m_panel->Update();
    }
    switch (m_state204) {
    case 2:
        if (m_panel && m_panel->IsFinished()) {
            if (m_flags218 & 2) {
                if (!m_panel->GetResult()) {
                    void* sound = *reinterpret_cast<void**>(g_1415681b8 + 0x918);
                    if (sound) sub_140801350(sound, 0x42, 4, 0, 0);
                }
                m_state208 = m_state204;
                m_state204 = -1;
                m_unk21c = 0;
            } else {
                sub_1407b7d40();
            }
        }
        break;
    case 3:
        if (m_panel && m_panel->IsFinished()) {
            m_state208 = m_state204;
            m_state204 = -1;
        }
        break;
    case 0:
    case 1:
    case 5:
    case 6: {
        void* talk = *reinterpret_cast<void**>(system + 0x948);
        bool next = false;
        if (m_unk220) {
            if (!talk || sub_14081afb0(talk, m_unk224)) next = true;
        } else {
            m_timer240 += elapsed;
            if (m_timer240 >= 3.0f) next = true;
        }
        if (next) {
            if (!m_panel || !m_panel->IsFinished()) {
                m_panel->Advance();
                m_timer240 = 0;
                m_unk220 = 0;
            }
        }
        if (m_panel && m_panel->IsFinished()) {
            sub_1407b5410();
        }
        break;
    }
    case 4: {
        void* talk = *reinterpret_cast<void**>(system + 0x948);
        bool next = false;
        if (m_unk220) {
            if (!talk || sub_14081afb0(talk, m_unk224)) next = true;
        } else {
            m_timer240 += elapsed;
            if (m_timer240 >= 3.0f) next = true;
        }
        if (next) {
            if (!m_panel || !m_panel->IsFinished()) {
                m_panel->Advance();
                m_timer240 = 0;
                m_unk220 = 0;
            }
        }
        if (m_panel && m_panel->IsFinished()) {
            m_vec278.push_back(m_unk23c);
            m_state208 = m_state204;
            m_state204 = -1;
        }
        break;
    }
    default:
        if (!m_panel || !m_panel->IsFinished()) {
            sub_140183ff0("TalkEndBug! CallEngineer!");
            sub_1407b5800(0, 1);
        }
        break;
    }
    Menu::OggyBase::vf09(elapsed);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
