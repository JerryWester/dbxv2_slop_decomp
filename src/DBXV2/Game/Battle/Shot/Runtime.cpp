#include "Game/Battle/Shot/Runtime.h"

#include "Eva/EmObject.h"
#include "Game/Battle/Core/MainSystem.h"
#include "Game/Battle/Shot/Manager.h"
#include "Game/Common/JobManager.h"

namespace XG {
namespace Game {
namespace Battle {

// External battle/mob helpers called by Shot::Runtime.
extern int GetLocalPlayerIndex(void* localContext);            // 0x140092050
extern int IsMobRemote(Mob* mob);                              // 0x1400d02d0
extern int IsMobAiOrBlocked(Mob* mob);                         // 0x1400d03e0
extern int IsBattlePausedOrEnding(Core::MainSystem* system);   // 0x140156310

extern Core::MainSystem* g_mainSystemShotRuntime;              // 0x1415681c0

namespace Shot {

namespace {

int s_shotNetKeyStride = 0x10000;  // 0x14148a13c

}  // namespace

// 0x14025f5a0
Runtime::Runtime(Resource* resource)
    : Job::Helper(),
      m_resource18(resource),
      m_actorArray20(nullptr),
      m_freePool28(),
      m_activeCount40(0),
      m_activeActors48(),
      m_nextNetKey58(0),
      m_lastLocalPlayerIdx5c(0),
      m_lock60(0),
      m_unk88(0) {
    unsigned int refCount = static_cast<unsigned int>(resource->m_refCount78);
    unsigned int loadFlag = static_cast<unsigned int>(resource->m_loadFlag7c);
    unsigned int vfxCount = static_cast<unsigned int>(resource->m_vfxObjects58.size());
    if (vfxCount != 0u) {
        unsigned int poolSize = kInitialPoolSize;
        unsigned int basePool = poolSize;
        while ((basePool >> 1) < vfxCount) {
            basePool += basePool;
        }
        unsigned int mult = (refCount > loadFlag) ? refCount : loadFlag;
        unsigned int scaled = basePool * mult;
        if (scaled >= poolSize) {
            poolSize = (scaled > kMaxPoolSize) ? kMaxPoolSize : scaled;
        }

        int maxNodes = 1;
        int maxModelGroups = 1;
        int maxMaterials = 1;
        for (unsigned int i = 0; i < vfxCount; ++i) {
            ShotObjectResource& obj = resource->m_vfxObjects58[i];
            if (maxNodes <= obj.m_object->GetNodeCount()) {
                maxNodes = obj.m_object->GetNodeCount();
            }
            if (maxModelGroups <= obj.m_object->GetModelGroupCount()) {
                maxModelGroups = obj.m_object->GetModelGroupCount();
            }
            if (maxMaterials <= obj.m_object->GetMaterialCount()) {
                maxMaterials = obj.m_object->GetMaterialCount();
            }
        }

        m_actorArray20 = XG_NEW Actor[poolSize];
        if (m_actorArray20 != nullptr) {
            m_freePool28.resize(poolSize);
            for (unsigned int i = 0; i < m_freePool28.size(); ++i) {
                Actor* actor = &m_actorArray20[i];
                Job::QueuePrefix* queue = reinterpret_cast<Job::QueuePrefix*>(
                    Common::JobManager::GetInstancePtr()->GetSection(kActorUpdateJobSection));
                Job::HandlePrefix* job = RegisterJobImpl(queue, this, &Runtime::RunActorJob, actor);
                job->SetActive(0);
                actor->InitPool(resource, maxNodes, maxModelGroups, maxMaterials, job);
                m_freePool28[i] = actor;
            }
        }

        Job::QueuePrefix* cleanupQueue = reinterpret_cast<Job::QueuePrefix*>(
            Common::JobManager::GetInstancePtr()->GetSection(kCleanupJobSection));
        RegisterJob(cleanupQueue, this, &Runtime::CollectFinishedActors, nullptr);
    }

    Core::MainSystem* sys = g_mainSystemShotRuntime;
    if (sys != nullptr) {
        m_nextNetKey58 = GetLocalPlayerIndex(sys->GetLocalContext7C()) * s_shotNetKeyStride;
        m_lastLocalPlayerIdx5c = GetLocalPlayerIndex(sys->GetLocalContext7C());
    }
}

// 0x14025f9b0
Runtime::~Runtime() {
    Clear();
    for (unsigned int i = 0; i < m_freePool28.size(); ++i) {
        if (m_freePool28[i] != nullptr) {
            m_freePool28[i]->Deactivate(0);
        }
        m_freePool28[i] = nullptr;
    }
    m_freePool28.resize(0);
    if (m_actorArray20 != nullptr) {
        delete[] m_actorArray20;
        m_actorArray20 = nullptr;
    }
}

// 0x14025fb50
void Runtime::Update(void* arg0, int arg1) {
    MonitorLock lock(m_lock60);
    if (!m_activeActors48.empty()) {
        for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
            (*it)->vf01(static_cast<Mob*>(arg0), arg1);
        }
    }
}

// 0x14025fbe0
void Runtime::PostUpdate() {
    MonitorLock lock(m_lock60);
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        (*it)->Deactivate(0);
    }
    m_activeActors48.clear();
    if (m_actorArray20 != nullptr) {
        for (unsigned int i = 0; i < m_freePool28.size(); ++i) {
            m_freePool28[i] = &m_actorArray20[i];
        }
    }
    m_activeCount40 = 0;
}

// 0x14025fce0
Actor* Runtime::SpawnShot(int bsaIndex, const Eva::EmVector* pos, const Eva::EmVector* rot,
                          Mob* owner, Mob* target, const Eva::EmMatrix* mat,
                          std::uint16_t flags, int param) {
    Actor* actor = AllocateActor(owner, &param);
    if (actor != nullptr) {
        ShotSpawnParams params;
        params.m_bsaIndex00 = bsaIndex;
        params.m_owner08 = owner;
        params.m_target10 = target;
        params.m_pos20 = *pos;
        params.m_rot30 = *rot;
        params.m_mat40 = mat;
        params.m_netKey48 = param;
        params.m_flags4c = flags;
        actor->Spawn(&params);
    }
    return actor;
}

// 0x14025fda0
Actor* Runtime::SpawnNetShot(const ShotNetSpawnPacket* pkt, Mob* owner, Mob* target, int param) {
    Actor* actor = AllocateActor(owner, &param);
    if (actor != nullptr) {
        actor->SpawnNet(pkt, owner, target, param);
    }
    return actor;
}

// 0x14025fe10
void Runtime::CancelByOwner(Mob* owner) {
    MonitorLock lock(m_lock60);
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        (*it)->vf04(owner);
    }
}

// 0x14025fe90
IActor* Runtime::FindActor(Mob* owner, int index) {
    MonitorLock lock(m_lock60);
    int matchIdx = 0;
    std::list<Actor*>::iterator end = m_activeActors48.end();
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != end; ++it) {
        Actor* actor = *it;
        if (actor->vf15() == 0 && owner == actor->m_owner3c8) {
            if (index == matchIdx++) {
                return actor;
            }
        }
    }
    return nullptr;
}

// 0x14025ff40
IActor* Runtime::FindActorByKey(Mob* owner, int key) {
    MonitorLock lock(m_lock60);
    std::list<Actor*>::iterator end = m_activeActors48.end();
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != end; ++it) {
        Actor* actor = *it;
        if (owner == actor->m_owner3c8 && actor->vf33() == key) {
            return actor;
        }
    }
    return nullptr;
}

// 0x14025ffe0
unsigned int Runtime::CountByOwner(Mob* owner) {
    unsigned int count = 0;
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        Actor* actor = *it;
        if (actor->vf15() == 0 && owner == actor->m_owner3c8) {
            ++count;
        }
    }
    return count;
}

// 0x140260060
void Runtime::SetTimeScale(Mob* owner, float scale, float duration) {
    MonitorLock lock(m_lock60);
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        (*it)->vf02(owner, scale, duration);
    }
}

// 0x140260100
void Runtime::SetSpeedScale(Mob* owner, float scale, float duration) {
    MonitorLock lock(m_lock60);
    float bestScore = 0.0f;
    std::list<Actor*> bestActors;
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        Actor* actor = *it;
        if (owner == actor->m_owner3c8) {
            float score = actor->GetSpeedMetric(scale);
            if (bestScore < score) {
                bestScore = score;
                bestActors.clear();
                bestActors.push_front(actor);
            } else if (bestScore == score) {
                bestActors.push_front(actor);
            }
        }
    }
    for (std::list<Actor*>::iterator it = bestActors.begin(); it != bestActors.end(); ++it) {
        if (*it != nullptr) {
            (*it)->vf02(owner, scale, duration);
        }
    }
}

// 0x140260320
void Runtime::SetFlag(Mob* owner, int flag) {
    MonitorLock lock(m_lock60);
    if (!m_activeActors48.empty()) {
        for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
            (*it)->SetFlag(owner, flag);
        }
    }
}

// 0x1402603b0
void Runtime::SetAlpha(Mob* owner, float alpha) {
    MonitorLock lock(m_lock60);
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        (*it)->SetAlpha(owner, alpha);
    }
}

// 0x140260440
void Runtime::Init(void* havokWorld) {
    for (unsigned int i = 0; i < m_freePool28.size(); ++i) {
        if (m_freePool28[i] != nullptr) {
            m_freePool28[i]->vf05(havokWorld);
        }
    }
}

// 0x1402604b0
void Runtime::SetHavokWorld(void* havokWorld) {
    if (havokWorld == nullptr) {
        return;
    }
    MonitorLock lock(m_lock60);
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end(); ++it) {
        (*it)->SetHavokWorldDynamic(havokWorld);
    }
}

// 0x140260540
Actor* Runtime::AllocateActor(Mob* owner, int* outNetKey) {
    MonitorLock lock(m_lock60);
    if (owner == nullptr || m_activeCount40 >= m_freePool28.size()) {
        return nullptr;
    }
    if (*outNetKey == -1) {
        if (IsMobRemote(owner) != 0 && IsMobAiOrBlocked(owner) != 0) {
            return nullptr;
        }
        Core::MainSystem* sys = g_mainSystemShotRuntime;
        if (sys != nullptr) {
            void* ctx = sys->GetLocalContext7C();
            if (GetLocalPlayerIndex(ctx) != m_lastLocalPlayerIdx5c) {
                m_nextNetKey58 -= m_lastLocalPlayerIdx5c * s_shotNetKeyStride;
                m_nextNetKey58 += s_shotNetKeyStride * GetLocalPlayerIndex(ctx);
                m_lastLocalPlayerIdx5c = GetLocalPlayerIndex(ctx);
            }
        }
        *outNetKey = m_nextNetKey58++;
        sys = g_mainSystemShotRuntime;
        if (sys != nullptr) {
            void* ctx = sys->GetLocalContext7C();
            unsigned int limit = static_cast<unsigned int>((GetLocalPlayerIndex(ctx) + 1) * s_shotNetKeyStride);
            if (static_cast<unsigned int>(*outNetKey) >= limit) {
                *outNetKey = s_shotNetKeyStride * GetLocalPlayerIndex(ctx);
            }
        }
    }
    Actor* actor = m_freePool28[m_activeCount40++];
    m_activeActors48.push_back(actor);
    return actor;
}

// 0x1402606e0
void Runtime::CollectFinishedActors(Job::HandlePrefix*) {
    for (std::list<Actor*>::iterator it = m_activeActors48.begin(); it != m_activeActors48.end();) {
        Actor* actor = *it;
        if (actor->vf14() == 0) {
            actor->Deactivate(0);
            it = m_activeActors48.erase(it);
            --m_activeCount40;
            m_freePool28[m_activeCount40] = actor;
        } else {
            ++it;
        }
    }
}

// 0x1402607a0
void Runtime::RunActorJob(Job::HandlePrefix* job) {
    Actor* actor = static_cast<Actor*>(job->GetTarget());
    if (actor == nullptr) {
        return;
    }
    Core::MainSystem* sys = g_mainSystemShotRuntime;
    if (sys != nullptr && IsBattlePausedOrEnding(sys) != 0) {
        return;
    }
    actor->vf00();
}

}  // namespace Shot
}  // namespace Battle
}  // namespace Game
}  // namespace XG
