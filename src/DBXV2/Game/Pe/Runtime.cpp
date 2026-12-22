#include "Game/Pe/Runtime.h"

#include "Game/Pe/Actor.h"
#include "Job/Functor.h"
#include "PostFx/PostFxInterface.h"
#include "XG/Heap.h"

namespace XG {

extern template class RENDERPASS_API Singleton<PostFx::PostFxInterface>;

namespace Job {

inline Helper::~Helper() { Clear(); }

}  // namespace Job

namespace Game {
namespace Pe {

// Partial views; names are GUESSES.
struct StageEffects;
struct ScreenEffects {
    unsigned char m_unk00[0x12];
    unsigned short m_enable12;
    unsigned char m_unk14[2];
    unsigned short m_enable16;
    unsigned short m_enable18;
    unsigned char m_unk1a[0x14c - 0x1a];
    float m_value14c;
};
extern "C" {
extern StageEffects* dat_14157f5b8;
ScreenEffects* sub_1402d0a10(StageEffects* effects, unsigned int screen);
}

Runtime::Runtime(Resource* resource) : m_actors(nullptr), m_used(0), m_states(nullptr), m_monitor(0) {
    m_actors = XG_NEW Actor[kActorCount];
    m_free.resize(kActorCount);
    for (unsigned int i = 0; i < m_free.size(); ++i) {
        Actor* actor = &m_actors[i];
        actor->SetResource(resource);
        m_free[i] = actor;
    }
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states != nullptr && PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxColorFilterStateMgr() != nullptr) {
        const unsigned int count = states->m_screen_num;
        m_states = XG_NEW PostFx::PostFxState_Yebis[count];
        if (m_states != nullptr) {
            for (unsigned int i = 0; i < count; ++i) {
                states->GetState(m_states[i], i);
            }
        }
    }
}

Runtime::~Runtime() {
    Clear();
    if (m_states != nullptr) {
        delete[] m_states;
        m_states = nullptr;
    }
    if (m_actors != nullptr) {
        delete[] m_actors;
        m_actors = nullptr;
    }
}

void Runtime::Apply() {
    for (Actor* actor : m_playing) {
        actor->Apply();
    }
}

void Runtime::Stop(Vfx::IVfxOwner* owner) {
    MonitorLock lock(m_monitor);
    for (Actor* actor : m_playing) {
        actor->Stop(owner);
    }
}

__forceinline void Runtime::ReleaseActors() {
    RestoreStates();
    for (Actor* actor : m_playing) {
        actor->Reset();
    }
    m_playing.clear();
    for (unsigned int i = 0; i < m_free.size(); ++i) {
        m_free[i] = &m_actors[i];
    }
    m_used = 0;
}

void Runtime::Reset() {
    MonitorLock lock(m_monitor);
    ReleaseActors();
}

void Runtime::sub_14079ccf0(Vfx::IVfxOwner* owner) {
    MonitorLock lock(m_monitor);
    for (std::list<Actor*>::iterator it = m_playing.begin(); it != m_playing.end(); ++it) {
        (*it)->sub_14079a220(owner);
    }
}

void Runtime::Detach(Vfx::IVfxOwner* owner) {
    MonitorLock lock(m_monitor);
    for (Actor* actor : m_playing) {
        actor->Detach(owner);
    }
}

void Runtime::RegisterJobs(Job::QueuePrefix* actor_queue0, Job::QueuePrefix* queue, Job::QueuePrefix* actor_queue1) {
    {
        MonitorLock lock(m_monitor);
        ReleaseActors();
    }
    Clear();
    RegisterJobImpl(queue, this, &Runtime::Update, nullptr);
    for (unsigned int i = 0; i < m_free.size(); ++i) {
        m_actors[i].RegisterJobs(actor_queue0, actor_queue1);
    }
}

void Runtime::SetActive(int active) {
    for (std::list<Actor*>::iterator it = m_playing.begin(); it != m_playing.end(); ++it) {
        (*it)->SetActive(active);
    }
}

// Among the actors of the same screens a new one goes in front of those that
// do not have a higher priority.
void Runtime::Play(const EffectParam& param) {
    MonitorLock lock(m_monitor);
    if (m_used < m_free.size()) {
        ActorParam start;
        start.id = param.id;
        start.owner = param.owner;
        start.bone = param.bone;
        start.position = param.position;
        start.value30 = param.value30;
        start.screen = param.screen;
        start.value3c = param.value3c;
        Actor* idle = m_free[m_used++];
        idle->Start(start);
        Actor* actor = idle;
        for (std::list<Actor*>::iterator it = m_playing.begin(), end = m_playing.end(); it != end; ++it) {
            Actor* other = *it;
            const unsigned short priority = actor->GetPriority();
            if (other->GetPriority() <= priority && ((*it)->GetScreens() & actor->GetScreens()) == 0) {
                m_playing.insert(it, actor);
                return;
            }
        }
        m_playing.push_back(actor);
    }
}

void Runtime::sub_14079d1d0() {
    for (Actor* actor : m_playing) {
        actor->vf00();
    }
}

void Runtime::Update(Job::HandlePrefix*) {
    if (!m_playing.empty()) {
        RestoreStates();
        std::list<Actor*>::iterator it = m_playing.begin();
        const std::list<Actor*>::iterator end = m_playing.end();
        while (it != end) {
            Actor* actor = *it;
            if (!actor->IsPlaying()) {
                actor->Reset();
                it = m_playing.erase(it);
                --m_used;
                m_free[m_used] = actor;
            } else {
                actor->vf01();
                ++it;
            }
        }
        for (it = m_playing.begin(); it != end; ++it) {
            (*it)->Apply();
        }
    }
}

// Puts back what the actors changed in the last frame. Some of the values
// belong to the stage and come from its current effects.
void Runtime::RestoreStates() {
    if (m_states == nullptr) {
        return;
    }
    PostFx::PostFxStateMgrYebis* states = PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxStateMgr();
    if (states != nullptr) {
        PostFx::PostFxState_Yebis state;
        for (unsigned int i = 0; i < states->m_screen_num; ++i) {
            states->GetState(state, i);
            const PostFx::PostFxState_Yebis& saved = m_states[i];
            state.u04 = saved.u04;
            state.u48 = saved.u48;
            state.u05 = saved.u05;
            state.feedback_enable = saved.feedback_enable;
            state.u0f = saved.u0f;
            state.u50 = saved.u50;
            state.u60 = saved.u60;
            state.u64 = saved.u64;
            state.u68 = saved.u68;
            const ScreenEffects* effects = sub_1402d0a10(dat_14157f5b8, i);
            if (effects != nullptr) {
                state.u07 = effects->m_enable12 != 0;
                state.uc0 = effects->m_value14c;
                state.u08 = effects->m_enable18 != 0;
                state.u02 = effects->m_enable16 != 0;
            }
            if (states->m_states != nullptr && i < states->m_screen_num) {
                states->m_states[i] = state;
            }
        }
    }
    PostFx::PostFxColorFilterStateMgrYebis* filters =
        PostFx::PostFxInterface::GetInstancePtr()->GetYebisPostFxColorFilterStateMgr();
    if (filters != nullptr) {
        const PostFx::PostFxColorFilterState_Yebis filter;
        for (unsigned int i = 0; i < filters->m_screen_num; ++i) {
            if (filters->m_states != nullptr && i < filters->m_screen_num) {
                filters->m_states[i] = filter;
            }
        }
    }
}

}  // namespace Pe
}  // namespace Game
}  // namespace XG
