#pragma once
// XG::Game::Common::SceneDynToonLightManager: hands out ids for the scene's
// DynToon light sources and owns what each one was set up with (its toon
// container and rendering unit controller).
#include <unordered_map>
#include <vector>
#include "XG/Api.h"
#include "XG/Singleton.h"
#include "DynToon/DynToonLightSource.h"
#include "DynToon/DynToonLightInterface.h"

namespace XG {
class SingletonObjList;
namespace Eva { class EmLight; }
namespace DynToon {
class DynToonContainer;
class DynToonRUController;
}  // namespace DynToon

namespace Game {
namespace Common {

class RENDERPASS_API SceneDynToonLightManager : public Singleton<SceneDynToonLightManager> {
public:
    struct InitParam {
        InitParam() : num(8) {}
        int num;
    };

    // Strategies addLightSource uses to get, and later give back, the toon
    // container and the rendering unit controller of a light source.
    class IDynTCAcquirer {
    public:
        virtual ~IDynTCAcquirer() {}
        virtual DynToon::DynToonContainer* Acquire() = 0;
    };
    class IDynTCReleaser {
    public:
        virtual ~IDynTCReleaser() {}
        virtual void Release(DynToon::DynToonContainer* container) = 0;
    };
    class IDynTRUCAcquirer {
    public:
        virtual ~IDynTRUCAcquirer() {}
        virtual DynToon::DynToonRUController* Acquire(DynToon::DynToonContainer* container,
                                                      DynToon::DynToonRUController* dst) = 0;
    };
    class IDynTRUCReleaser {
    public:
        virtual ~IDynTRUCReleaser() {}
        virtual void Release(DynToon::DynToonRUController* controller) = 0;
    };

    SceneDynToonLightManager();
    virtual ~SceneDynToonLightManager() { Finalize(); }

    void Initialize(const InitParam& param);
    void Finalize();
    int IsInitialized() const { return m_initialized; }

    int CreateAddLightSourceBasicFromDyt(const void* dyt, int size);
    int CreateAddLightSourceBasicFromDynTC(DynToon::DynToonContainer* container);
    int CreateAddLightSourceBasicFromDynTRUC(DynToon::DynToonRUController* controller);
    int CreateAddLightSourceEmLightFromDyt(const void* dyt, int size, Eva::EmLight* light);
    int CreateAddLightSourceEmLightFromDynTC(DynToon::DynToonContainer* container, Eva::EmLight* light);
    int CreateAddLightSourceEmLightFromDynTRUC(DynToon::DynToonRUController* controller, Eva::EmLight* light);
    void RemoveLightSource(int id);
    void RemoveAllLightSource() {
        for (int i = 0; i < m_num; ++i) {
            if (isLightSrcIdUsed(i)) removeLightSource(i);
        }
    }

    DynToon::IDynToonLightSource* GetLightSource(int id);
    DynToon::DynToonRUController* GetDynToonRUController(int id);

    int CreateUnlitLightSource(DynToon::DynToonRUController* controller);
#ifndef XG_NO_INLINE_RELEASE_UNLIT
    void ReleaseUnlitLightSource() {
        DynToon::DynToonLightInterface* light_interface = Singleton<DynToon::DynToonLightInterface>::GetInstancePtr();
        if (light_interface && m_unlit) {
            light_interface->ReleaseLightSource(m_unlit);
            m_unlit = nullptr;
        }
    }
#else
    void ReleaseUnlitLightSource();
#endif
#ifdef RENDERPASS_EXPORTS
    const DynToon::IDynToonLightSource* GetUnlitLightSource() { return m_unlit; }
#else
    const DynToon::IDynToonLightSource* GetUnlitLightSource();  // DBXV2 imports it
#endif

protected:
    int addLightSource(DynToon::IDynToonLightSource* source, IDynTCAcquirer& tc_acquirer,
                       IDynTCReleaser* tc_releaser, IDynTRUCAcquirer& truc_acquirer,
                       IDynTRUCReleaser* truc_releaser);
    DynToon::IDynToonLightSource* removeLightSource(int id);

    int allocLightSrcId();
    void freeLightSrcId(int id) {
        if (m_initialized && m_used[id]) m_used[id] = 0;
    }
    void freeAllLightSrcId() {
        if (!m_initialized) return;
        for (int i = 0; i < m_num; ++i) m_used[i] = 0;
    }
    int isLightSrcIdUsed(int id) {
        if (m_used) return m_used[id];
        return 0;
    }

private:
    typedef std::pair<DynToon::DynToonContainer*, IDynTCReleaser*> DynTCInfo;
    typedef std::pair<DynToon::DynToonRUController*, IDynTRUCReleaser*> DynTRUCInfo;
    struct Entry {
        Entry() : source(nullptr) {}
        Entry(DynToon::IDynToonLightSource* source_, const DynTCInfo& tc_, const DynTRUCInfo& truc_)
            : source(source_), tc(tc_), truc(truc_) {}
        DynToon::IDynToonLightSource* source;
        DynTCInfo tc;
        DynTRUCInfo truc;
    };

    // Not copyable: the DLL exports neither of these two for this class.
    SceneDynToonLightManager(const SceneDynToonLightManager&) = delete;
    SceneDynToonLightManager& operator=(const SceneDynToonLightManager&) = delete;

    int m_initialized;                           // 0x08
    SingletonObjList* m_singletons;                // 0x10
    int m_num;                                   // 0x18
    int* m_used;                                 // 0x20
    std::unordered_map<int, Entry> m_entries;    // 0x28
    DynToon::DynToonRUController* m_controllers; // 0x68
    DynToon::IDynToonLightSource* m_unlit;       // 0x70
};

}  // namespace Common
}  // namespace Game
}  // namespace XG
