#include "Game/Lobby/VfxManager.h"

#include "Game/Common/FrameTiming.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/StringUtil.h"
#include "Game/Lobby/CLobbySound.h"
#include "Game/Lobby/CMapAdaptor.h"
#include "Game/Pe/Manager.h"
#include "Game/Vfx/Manager.h"
#include "XG/MapObject.h"

int sub_1403f7800();                                   // 0x1403f7800
int sub_14019b3e0(XG::Game::Vfx::Manager* manager);    // 0x14019b3e0 whether its file is there

namespace XG {
namespace Game {
namespace Lobby {

VfxManager::VfxManager() {
    // Both subsystems register themselves in their globals from their constructors.
    XG_NEW Vfx::Manager();
    m_requests.clear();
    m_mapEffects.clear();
    XG_NEW Pe::Manager();
}

VfxManager::~VfxManager() {
    std::vector<CLobbyVfxOwner*>::iterator it = m_owners.begin();
    std::vector<CLobbyVfxOwner*>::iterator end = m_owners.end();
    for (; it != end; ++it) {
        CLobbyVfxOwner* owner = *it;
        Vfx::Manager::GetInstancePtr()->Func964270(owner);
        owner->Reset();
    }

    ClearRequests();

    for (unsigned int i = 0; i < m_owners.size(); ++i) {
        if (m_owners[i] != nullptr) {
            delete m_owners[i];
            m_owners[i] = nullptr;
        }
    }
    std::vector<CLobbyVfxOwner*>().swap(m_owners);

    Vfx::Manager::GetInstancePtr()->Func39D0(-1);
    Pe::Manager::GetInstancePtr()->Reset();
    Vfx::Manager::GetInstancePtr()->Func49A0();
    Pe::Manager::GetInstancePtr()->Release();

    delete Vfx::Manager::GetInstancePtr();
    delete Pe::Manager::GetInstancePtr();
}

CLobbyVfxOwner* VfxManager::TakeOwner() {
    for (unsigned int i = 0; i < m_owners.size(); ++i) {
        if (m_owners[i]->m_used == 0) {
            m_owners[i]->m_used = 1;
            return m_owners[i];
        }
    }
    return nullptr;
}

void VfxManager::AddMapEffect(const MobVfxParam& param, MapObject* object, int type) {
    LobbyVfxRequest* request = XG_NEW LobbyVfxRequest();
    request->m_param.Get() = param;
    request->m_object = object;
    if (type != -1) {
        request->m_type = type;
        if (type == 0 && sub_1403f7800()) request->m_id = 5;
    }
    m_mutex.Lock();
    m_mapEffects.push_back(request);
    m_mutex.Unlock();
}

void VfxManager::Play(const MobVfxParam& param) {
    LobbyVfxRequest* request = XG_NEW LobbyVfxRequest();
    request->m_param.Get() = param;
    m_mutex.Lock();
    m_requests.push_back(request);
    m_mutex.Unlock();
}

CLobbyVfxOwner* VfxManager::PlayOnObject(const MobVfxParam& param, MapObject* object, int type, int instance) {
    CLobbyVfxOwner* owner = TakeOwner();
    if (owner) {
        LobbyVfxRequest* request = XG_NEW LobbyVfxRequest();
        request->m_param.Get() = param;
        request->m_param.m_owner = owner;
        request->m_object = object;
        if (type != -1) {
            request->m_type = type;
            if (type == 0 && sub_1403f7800()) request->m_id = 5;
        }
        owner->m_state = CLobbyVfxOwner::STATE_PLACED;
        owner->m_object = request->m_object;
        Eva::EmMatrix matrix = Eva::EmMathConst::mIdentity;
        if (object) {
            if (instance == -1) {
                matrix = object->m_matrix;
            } else {
                object->GetInstanceMatrix(instance, matrix);
            }
        }
        owner->m_matrix = matrix;
        AddRequest(request);
    }
    return owner;
}

void VfxManager::PlayScreen(const Pe::EffectParam& param, MapObject* object) {
    CLobbyVfxOwner* owner = TakeOwner();
    if (owner) {
        LobbyScreenRequest* request = XG_NEW LobbyScreenRequest();
        request->m_param.Get() = param;
        request->m_param.m_owner = owner;
        request->m_state = CLobbyVfxOwner::STATE_PLACED;
        request->m_object = object;
        owner->m_state = request->m_state;
        owner->m_object = request->m_object;
        m_mutex.Lock();
        m_screenRequests.push_back(request);
        m_mutex.Unlock();
    }
}

void VfxManager::Setup() {
    Common::JobManager* jobs = Common::JobManager::GetInstancePtr();
    Vfx::Manager* effects = Vfx::Manager::GetInstancePtr();
    effects->SetQueues(reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(16)),
                       reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(18)), jobs->GetSection(23));

    jobs = Common::JobManager::GetInstancePtr();
    Pe::Manager* screen = Pe::Manager::GetInstancePtr();
    screen->RegisterJobs(reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(16)),
                         reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(18)),
                         reinterpret_cast<Job::QueuePrefix*>(jobs->GetSection(23)));
    screen->CreateRuntime();

    if (m_owners.size() == 0) {
        m_owners.resize(100);
        for (int i = 0; i < 100; ++i) m_owners[i] = XG_NEW CLobbyVfxOwner();
    }
}

void VfxManager::PlayMapEffects(int alternate) {
    for (std::vector<LobbyVfxRequest*>::iterator it = m_mapEffects.begin(), end = m_mapEffects.end(); it != end; ++it) {
        void* world = (*it)->m_object->m_world;
        if (world != CMapAdaptor::GetInstance()->sub_1403b2c30()) continue;
        MobVfxParam param = (*it)->m_param.Get();
        if (alternate) {
            switch ((*it)->m_param.m_effect) {
                case 42: param.m_effectId00 = 46; break;
                case 43: param.m_effectId00 = 47; break;
                case 44: param.m_effectId00 = 48; break;
                case 45: param.m_effectId00 = 49; break;
            }
        }
        PlayOnObject(param, (*it)->m_object, (*it)->m_type, -1);
    }

    for (std::vector<LobbyScreenRequest*>::iterator it = m_mapScreenEffects.begin(), end = m_mapScreenEffects.end();
         it != end; ++it) {
        void* world = (*it)->m_object->m_world;
        if (world != CMapAdaptor::GetInstance()->sub_1403b2c30()) continue;
        PlayScreen((*it)->m_param.Get(), (*it)->m_object);
    }
}

void VfxManager::ResetOwners() {
    const auto end = m_owners.end();
    for (auto it = m_owners.begin(); it != end; ++it) {
        CLobbyVfxOwner* owner = *it;
        Vfx::Manager::GetInstancePtr()->Func964270(owner);
        owner->Reset();
    }
}

void VfxManager::ClearRequests() {
    m_mutex.Lock();
    for (std::vector<LobbyVfxRequest*>::iterator it = m_requests.begin(); it != m_requests.end();) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
        it = m_requests.erase(it);
    }
    FreeVector(m_requests);

    for (std::vector<LobbyVfxRequest*>::iterator it = m_mapEffects.begin(); it != m_mapEffects.end();) {
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
        it = m_mapEffects.erase(it);
    }
    FreeVector(m_mapEffects);
    m_mutex.Unlock();
}

void VfxManager::Release() {
    Vfx::Manager::GetInstancePtr()->Update();
}

int VfxManager::IsLoaded() {
    return Vfx::Manager::GetInstancePtr()->IsAllReady() && Pe::Manager::GetInstancePtr()->IsLoaded();
}

void VfxManager::Load(int flags) {
    Vfx::Manager::GetInstancePtr()->Func49A0();
    Pe::Manager::GetInstancePtr()->Release();

    Vfx::Manager* effects = Vfx::Manager::GetInstancePtr();
    if (flags & LOAD_11_0) effects->Request(11, 0, 0, 1, 1);
    if (flags & LOAD_1_0) effects->Request(1, 0, 0, 1, 1);
    if (flags & LOAD_0_3) effects->Request(0, 3, 0, 1, 1);
    if (flags & LOAD_0_7) effects->Request(0, 7, 0, 1, 1);
    if (flags & LOAD_0_8) effects->Request(0, 8, 0, 1, 1);
    if (flags & LOAD_11_64) effects->Request(11, 64, 0, 1, 1);
    if (flags & LOAD_1_64) effects->Request(1, 64, 0, 1, 1);
    if (flags & LOAD_0_6) effects->Request(0, 6, 0, 1, 1);
    if (sub_1403f7800() && (flags & LOAD_0_5)) effects->Request(0, 5, 0, 1, 1);
    Pe::Manager::GetInstancePtr()->Load();
}

void CLobbyVfxOwner::GetMatrix(Eva::EmMatrix& out) const {
    if (m_state == STATE_PLACED) out = m_matrix;
}

void CLobbyVfxOwner::vf10(Eva::EmVector& out) {
    out = Eva::EmVector(0.0f, 1.0f, 0.0f, 0.0f);
}

void CLobbyVfxOwner::vf11(Eva::EmVector& out) {
    out = Eva::EmVector(0.0f, 1.0f, 0.0f, 0.0f);
}

Vfx::EffectSfix32 CLobbyVfxOwner::GetMotionStep() {
    return Vfx::EffectSfix32(static_cast<int>(Common::GetFrameDelta() * 60.0f * 65536.0f));
}

int CLobbyVfxOwner::IsVisible() {
    return m_visible != 0;
}

int VfxManager::IsReady() {
    return sub_14019b3e0(Vfx::Manager::GetInstancePtr());
}

void VfxManager::SetVisible(int visible) {
    for (std::vector<CLobbyVfxOwner*>::iterator it = m_owners.begin(), end = m_owners.end(); it != end; ++it) {
        (*it)->m_visible = visible;
    }
}

void VfxManager::Init() {
    Vfx::Manager::GetInstancePtr()->Init();
}

void VfxManager::Flush(const float&) {
    Vfx::Manager* effects = Vfx::Manager::GetInstancePtr();
    Pe::Manager* screen = Pe::Manager::GetInstancePtr();
    for (std::vector<LobbyVfxRequest*>::iterator it = m_requests.begin(); it != m_requests.end();) {
        effects->Play(&(*it)->m_param.Get(), (*it)->m_type, (*it)->m_id, 0, -1, -1);
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
        it = m_requests.erase(it);
    }
    for (std::vector<LobbyScreenRequest*>::iterator it = m_screenRequests.begin(); it != m_screenRequests.end();) {
        screen->Play((*it)->m_param.Get());
        if (*it != nullptr) {
            delete *it;
            *it = nullptr;
        }
        it = m_screenRequests.erase(it);
    }
}

void VfxManager::PlayAtPlace(int effect, const char* place) {
    if (effect < 0 || place == nullptr) return;

    float angle = 0.0f;
    Eva::EmVector position(0.0f, 0.0f, 0.0f, 1.0f);
    CMapAdaptor* map = CMapAdaptor::GetInstance();
    if (!map->GetPlace(map->sub_1403b2b70(), place, &position, &angle, 1)) return;

    MobVfxParam param;
    param.m_effectId00 = effect;
    param.m_pos10 = position;
    VfxManager::GetInstance()->Play(param);

    if (effect == 20) {
        LobbySoundRequest sound;
        sound.m_cue = 23;
        sound.m_restart0c = 0;
        Common::FormatString(sound.m_name, sizeof(sound.m_name), "ScriptPlaySe_%03d", effect);
        CLobbySound::GetInstance()->Play(&sound, 0);
    }
}

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
