// XG::Game::Common::SceneDynToonLightManager: ids for the scene's DynToon
// light sources, and the strategies that set each one up and tear it down.
#include "Game/Common/SceneDynToonLightManager.h"
#include <string.h>
#include "DynToon/DynToonLightInterface.h"
#include "DynToon/DynToonRUController.h"
#include "DynToon/DynToonRendererInterface.h"
#include "XG/Heap.h"
#include "XG/SingletonObj.h"

namespace XG {

template class Singleton<Game::Common::SceneDynToonLightManager>;
template class SingletonObj<Game::Common::SceneDynToonLightManager>;

namespace Game {
namespace Common {

using DynToon::DynToonContainer;
using DynToon::DynToonLightInterface;
using DynToon::DynToonRendererInterface;
using DynToon::DynToonRUController;
using DynToon::IDynToonLightSource;

// Toon container strategies.
class CreateNewDynTCFromDyt : public SceneDynToonLightManager::IDynTCAcquirer {
public:
    CreateNewDynTCFromDyt(const void* dyt, int size) : m_dyt(dyt), m_size(size) {}
    virtual DynToonContainer* Acquire() {
        DynToonContainer* container = DynToonContainer::Instantiate(nullptr, -1, nullptr);
        DynToon::SetupDynToonContainerFromDyt(container, m_dyt, m_size);
        return container;
    }

private:
    const void* m_dyt;
    int m_size;
};

class AcquireCreatedDynTC : public SceneDynToonLightManager::IDynTCAcquirer {
public:
    explicit AcquireCreatedDynTC(DynToonContainer* container) : m_container(container) {}
    virtual DynToonContainer* Acquire() { return m_container; }

private:
    DynToonContainer* m_container;
};

class AcquireDynTCNop : public SceneDynToonLightManager::IDynTCAcquirer {
public:
    AcquireDynTCNop() {}
    virtual DynToonContainer* Acquire() { return nullptr; }
};

class ReleaseCreatedDynTC : public SceneDynToonLightManager::IDynTCReleaser {
public:
    ReleaseCreatedDynTC() {}
    virtual void Release(DynToonContainer* container) { delete container; }
};

class ReleaseDynTCNop : public SceneDynToonLightManager::IDynTCReleaser {
public:
    ReleaseDynTCNop() {}
    virtual void Release(DynToonContainer*) {}
};

// Rendering unit controller strategies.
class PrepareDefaultDynTRUC : public SceneDynToonLightManager::IDynTRUCAcquirer {
public:
    PrepareDefaultDynTRUC() {}
    virtual DynToonRUController* Acquire(DynToonContainer* container, DynToonRUController* dst) {
        DynToonRendererInterface* renderer = DynToonRendererInterface::GetInstancePtr();
        if (!renderer) return nullptr;
        renderer->PrepareToonRenderingUnit(dst, container);
        return dst;
    }
};

class AcquirePreparedDynTRUC : public SceneDynToonLightManager::IDynTRUCAcquirer {
public:
    explicit AcquirePreparedDynTRUC(DynToonRUController* controller) : m_controller(controller) {}
    virtual DynToonRUController* Acquire(DynToonContainer*, DynToonRUController*) { return m_controller; }

private:
    DynToonRUController* m_controller;
};

class ReleaseByDetachingDynTRU : public SceneDynToonLightManager::IDynTRUCReleaser {
public:
    ReleaseByDetachingDynTRU() {}
    virtual void Release(DynToonRUController* controller) { controller->DetachTRU(); }
};

class ReleaseDynTRUCNop : public SceneDynToonLightManager::IDynTRUCReleaser {
public:
    ReleaseDynTRUCNop() {}
    virtual void Release(DynToonRUController*) {}
};

SceneDynToonLightManager::SceneDynToonLightManager()
    : m_initialized(0), m_singletons(nullptr), m_num(8), m_used(nullptr), m_controllers(nullptr),
      m_unlit(nullptr) {}


void SceneDynToonLightManager::Initialize(const InitParam& param) {
    m_num = param.num;
    m_used = XG_NEW int[m_num]();
    m_controllers = XG_NEW DynToonRUController[m_num];
    for (int i = 0; i < m_num; ++i) m_used[i] = 0;

    SingletonObjList* singletons = XG_NEW SingletonObjList(32);
    m_singletons = singletons;
    singletons->push_back(XG_NEW SingletonObj<DynToonLightInterface>(XG_NEW DynToonLightInterface));

    if (DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr()) {
        light_interface->Initialize();
    }
    m_initialized = 1;
}

void SceneDynToonLightManager::Finalize() {
    m_initialized = 0;
    ReleaseUnlitLightSource();
    RemoveAllLightSource();

    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    if (light_interface && light_interface->IsInitialized()) light_interface->Finalize();

    XG_SAFE_DELETE_ARRAY(m_controllers);
    XG_SAFE_DELETE_ARRAY(m_used);
    if (SingletonObjList* singletons = m_singletons) {
        for (int i = (int)singletons->size() - 1; i >= 0; --i) {
            if (SingletonObjBase* obj = singletons->at(i)) {
                delete obj;
                singletons->at(i) = nullptr;
            }
        }
        delete singletons;
        m_singletons = nullptr;
    }
}

int SceneDynToonLightManager::CreateAddLightSourceBasicFromDyt(const void* dyt, int size) {
    if (!dyt) return -1;
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = light_interface->CreateLightSourceBasic();
    int id = -1;
    if (source) {
        CreateNewDynTCFromDyt tc_acquirer(dyt, size);
        IDynTCReleaser* tc_releaser = XG_NEW ReleaseCreatedDynTC;
        PrepareDefaultDynTRUC truc_acquirer;
        IDynTRUCReleaser* truc_releaser = XG_NEW ReleaseByDetachingDynTRU;
        id = addLightSource(source, tc_acquirer, tc_releaser, truc_acquirer, truc_releaser);
    }
    if (id == -1) light_interface->ReleaseLightSource(source);
    return id;
}

int SceneDynToonLightManager::CreateAddLightSourceBasicFromDynTC(DynToonContainer* container) {
    if (!container) return -1;
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = light_interface->CreateLightSourceBasic();
    int id = -1;
    if (source) {
        AcquireCreatedDynTC tc_acquirer(container);
        IDynTCReleaser* tc_releaser = XG_NEW ReleaseDynTCNop;
        PrepareDefaultDynTRUC truc_acquirer;
        IDynTRUCReleaser* truc_releaser = XG_NEW ReleaseByDetachingDynTRU;
        id = addLightSource(source, tc_acquirer, tc_releaser, truc_acquirer, truc_releaser);
    }
    if (id == -1) light_interface->ReleaseLightSource(source);
    return id;
}

int SceneDynToonLightManager::CreateAddLightSourceBasicFromDynTRUC(DynToonRUController* controller) {
    if (!controller) return -1;
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = light_interface->CreateLightSourceBasic();
    int id = -1;
    if (source) {
        AcquireDynTCNop tc_acquirer;
        IDynTCReleaser* tc_releaser = XG_NEW ReleaseDynTCNop;
        AcquirePreparedDynTRUC truc_acquirer(controller);
        IDynTRUCReleaser* truc_releaser = XG_NEW ReleaseDynTRUCNop;
        id = addLightSource(source, tc_acquirer, tc_releaser, truc_acquirer, truc_releaser);
    }
    if (id == -1) light_interface->ReleaseLightSource(source);
    return id;
}

int SceneDynToonLightManager::CreateAddLightSourceEmLightFromDyt(const void* dyt, int size, Eva::EmLight* light) {
    if (!dyt) return -1;
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = light_interface->CreateLightSourceEmLight(light);
    int id = -1;
    if (source) {
        CreateNewDynTCFromDyt tc_acquirer(dyt, size);
        IDynTCReleaser* tc_releaser = XG_NEW ReleaseCreatedDynTC;
        PrepareDefaultDynTRUC truc_acquirer;
        IDynTRUCReleaser* truc_releaser = XG_NEW ReleaseByDetachingDynTRU;
        id = addLightSource(source, tc_acquirer, tc_releaser, truc_acquirer, truc_releaser);
    }
    if (id == -1) light_interface->ReleaseLightSource(source);
    return id;
}

int SceneDynToonLightManager::CreateAddLightSourceEmLightFromDynTC(DynToonContainer* container,
                                                                   Eva::EmLight* light) {
    if (!container) return -1;
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = light_interface->CreateLightSourceEmLight(light);
    int id = -1;
    if (source) {
        AcquireCreatedDynTC tc_acquirer(container);
        IDynTCReleaser* tc_releaser = XG_NEW ReleaseDynTCNop;
        PrepareDefaultDynTRUC truc_acquirer;
        IDynTRUCReleaser* truc_releaser = XG_NEW ReleaseByDetachingDynTRU;
        id = addLightSource(source, tc_acquirer, tc_releaser, truc_acquirer, truc_releaser);
    }
    if (id == -1) light_interface->ReleaseLightSource(source);
    return id;
}

int SceneDynToonLightManager::CreateAddLightSourceEmLightFromDynTRUC(DynToonRUController* controller,
                                                                     Eva::EmLight* light) {
    if (!controller) return -1;
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = light_interface->CreateLightSourceEmLight(light);
    int id = -1;
    if (source) {
        AcquireDynTCNop tc_acquirer;
        IDynTCReleaser* tc_releaser = XG_NEW ReleaseDynTCNop;
        AcquirePreparedDynTRUC truc_acquirer(controller);
        IDynTRUCReleaser* truc_releaser = XG_NEW ReleaseDynTRUCNop;
        id = addLightSource(source, tc_acquirer, tc_releaser, truc_acquirer, truc_releaser);
    }
    if (id == -1) light_interface->ReleaseLightSource(source);
    return id;
}

void SceneDynToonLightManager::RemoveLightSource(int id) {
    DynToonLightInterface* light_interface = DynToonLightInterface::GetInstancePtr();
    IDynToonLightSource* source = removeLightSource(id);
    if (light_interface && source) light_interface->ReleaseLightSource(source);
}

IDynToonLightSource* SceneDynToonLightManager::GetLightSource(int id) {
    if (m_entries.find(id) != m_entries.end()) return m_entries[id].source;
    return nullptr;
}

DynToonRUController* SceneDynToonLightManager::GetDynToonRUController(int id) {
    if (m_entries.find(id) != m_entries.end()) {
        IDynToonLightSource* source = m_entries[id].source;
        if (source) return source->GetDynToonRUController();
    }
    return nullptr;
}

int SceneDynToonLightManager::CreateUnlitLightSource(DynToonRUController* controller) {
    if (!controller || m_unlit) return 0;
    m_unlit = DynToonLightInterface::GetInstancePtr()->CreateLightSourceBasic();
    if (!m_unlit) return 0;
    m_unlit->SetDynToonRUController(controller);
    m_unlit->SetBaseAlpha(1.0f);
    m_unlit->SetBlendAlpha(0.0f);
    return 1;
}

int SceneDynToonLightManager::addLightSource(IDynToonLightSource* source, IDynTCAcquirer& tc_acquirer,
                                             IDynTCReleaser* tc_releaser, IDynTRUCAcquirer& truc_acquirer,
                                             IDynTRUCReleaser* truc_releaser) {
    if (!source || !tc_releaser || !truc_releaser) return -1;
    int id = allocLightSrcId();
    if (id != -1) {
        DynToonContainer* container = tc_acquirer.Acquire();
        DynToonRUController* controller = truc_acquirer.Acquire(container, &m_controllers[id]);
        source->SetDynToonRUController(controller);
        m_entries.insert(std::make_pair(
            id, Entry(source, std::make_pair(container, tc_releaser), std::make_pair(controller, truc_releaser))));
        m_controllers[id].SetMainCluster(0);
        m_controllers[id].SetBlendCluster(0);
    }
    return id;
}

IDynToonLightSource* SceneDynToonLightManager::removeLightSource(int id) {
    IDynToonLightSource* source = nullptr;
    if (m_entries.find(id) != m_entries.end()) {
        Entry& entry = m_entries[id];
        source = entry.source;
        DynToonContainer* container = entry.tc.first;
        IDynTCReleaser* tc_releaser = entry.tc.second;
        DynToonRUController* controller = entry.truc.first;
        IDynTRUCReleaser* truc_releaser = entry.truc.second;
        m_entries.erase(id);
        source->SetDynToonRUController(nullptr);
        truc_releaser->Release(controller);
        m_controllers[id].DetachTRU();
        tc_releaser->Release(container);
        delete truc_releaser;
        delete tc_releaser;
    }
    freeLightSrcId(id);
    return source;
}

int SceneDynToonLightManager::allocLightSrcId() {
    if (m_initialized) {
        for (int i = 0; i < m_num; ++i) {
            if (!m_used[i]) {
                m_used[i] = 1;
                return i;
            }
        }
    }
    return -1;
}

}  // namespace Common
}  // namespace Game
}  // namespace XG
