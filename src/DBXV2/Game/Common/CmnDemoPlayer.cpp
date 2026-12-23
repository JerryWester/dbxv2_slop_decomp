#include "Game/Common/CmnDemoPlayer.h"
#include "Game/Common/CmnDemoActor.h"
#include "XG/Heap.h"
#include "Game/Battle/CameraManager.h"
#include "Game/Battle/SceneCtrl.h"
#include "Game/Common/CmnDemoStage.h"
#include "Game/Common/JobManager.h"
#include "Game/Common/Scene.h"
#include "Game/Pe/Manager.h"
#include "Job/Functor.h"

// Retail keeps the pointer-vector cleanup out of line. Use the SDK body.
extern template void std::vector<XG::Game::Common::DemoOwnedView*>::_Tidy();

// Helper cleanup is expanded here, as in the other owners; no native body.
namespace XG { namespace Job { inline Helper::~Helper() { Clear(); } } }

namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::Scene>;
namespace Game { namespace Vfx { class Manager; } }
}

namespace XG { namespace Game { namespace Common {
// Declaration-only view of the existing Demo::MainSystem singleton. The
// account/network names on the two folded getters do not describe this receiver.
struct DemoSystemView {
    int sub_140379540();
    int sub_1400431a0();                           // folded 0x1400431a0
    void sub_140379360();
    void sub_140379440();
    void sub_1403795c0();
};
extern DemoSystemView* dat_1415681e0;         // 0x1415681e0; use only

// Pointer-only views: no sizeof, construction or nonvirtual provider bodies.
struct DemoOwnedView { virtual ~DemoOwnedView(); };
struct DemoSceneView {
    struct Dispatch {
        void* (*destroy)(DemoSceneView*, unsigned int);
        void* unknown_slots01[11];
        void (*finalize)(DemoSceneView*);
    };
    const Dispatch* dispatch;
    void Finalize() { dispatch->finalize(this); }
    void Destroy() { dispatch->destroy(this, 1); }
};
struct DemoReleaseView {
    struct Dispatch { void (*release)(DemoReleaseView*); };
    const Dispatch* dispatch;
    void Release() { dispatch->release(this); }
};

extern CmnDemoStage* dat_14157f588;
extern Vfx::Manager* dat_141568368;
extern void* dat_14157fa70;
// C716/C717/C718: these bodies remain unread and outside this claim.
void sub_1402b53f0(CmnDemoStage* stage);
void sub_140963ad0(Vfx::Manager* manager);
void sub_140173910(void* sound_banks);

CmnDemoPlayer::CmnDemoPlayer()
    : m_owned120(nullptr), m_files128(2), m_loaded550(0), m_state554(0),
      m_unknown558(nullptr), m_unknown560(-1), m_unknown564(-1),
      m_unknown568(-1), m_unknown56c(-1), m_unknown570(-1),
      m_scene578(nullptr), m_name580(""), m_job5a0(nullptr),
      m_unknown5a8(nullptr), m_unknown5b0(nullptr), m_unknown5b8(nullptr),
      m_unknown5c0(nullptr), m_release5c8(nullptr), m_owned5d0(nullptr),
      m_owned5d8(nullptr), m_flags5e0(0) {
    for (unsigned int i = 0; i < 32; ++i) m_actors20[i] = nullptr;
}

Job::HandlePrefix* CmnDemoPlayer::RegisterJob(int section, JobCallback callback, void* owner) {
    return RegisterJobImpl(reinterpret_cast<Job::QueuePrefix*>(JobManager::GetInstancePtr()->GetSection(section)),
                           this, callback, owner);
}

void CmnDemoPlayer::sub_1402b0440() {
    dat_1415681e0->sub_140379360();
    dat_1415681e0->sub_140379440();
    Clear();
    Battle::ReleaseCharacterFiles(&m_files128);
    m_resources148.Clear();
    for (unsigned int i = 0; i < 32; ++i) {
        if (m_actors20[i]) m_actors20[i]->sub_1402b3170();
        if (m_actors20[i]) {
            delete m_actors20[i];
            m_actors20[i] = nullptr;
        }
    }
    if (dat_14157f588) dat_14157f588->Release();
    if (m_owned5d8) {
        delete m_owned5d8;
        m_owned5d8 = nullptr;
    }
    Scene::GetInstancePtr()->Finalize();
    if (m_flags5e0 & 2) Pe::Manager::GetInstancePtr()->Release();
    if (m_flags5e0 & 4) Battle::SceneCtrl::GetInstancePtr()->Finalize();
    if (m_flags5e0 & 8) sub_140963ad0(dat_141568368);
    if (m_flags5e0 & 16) Battle::CameraManager::GetInstancePtr()->Release();
    if (m_flags5e0 & 32) sub_140173910(dat_14157fa70);
    std::vector<DemoOwnedView*>* owned = m_owned5d0;
    if (owned) {
        for (int i = static_cast<int>(owned->size()) - 1; i >= 0; --i) {
            if (owned->at(i)) {
                delete owned->at(i);
                owned->at(i) = nullptr;
            }
        }
        delete owned;
        m_owned5d0 = nullptr;
    }
    if (m_release5c8) {
        m_release5c8->Release();
        m_release5c8 = nullptr;
    }
    if (m_scene578) m_scene578->Finalize();
    if (m_scene578) {
        m_scene578->Destroy();
        m_scene578 = nullptr;
    }
    if (m_owned120) {
        delete m_owned120;
        m_owned120 = nullptr;
    }
    m_loaded550 = 0;
    m_state554 = 0;
    m_flags5e0 = 0;
}

void CmnDemoPlayer::sub_1402b0fd0() {
    if (m_loaded550) {
        DemoSystemView* system = dat_1415681e0;
        if (!system->sub_1400431a0()) {
            sub_1402b53f0(dat_14157f588);
            m_state554 = 0;
            system->sub_1403795c0();
            m_job5a0 = RegisterJob(2, &CmnDemoPlayer::sub_1402b2a00, nullptr);
        }
    }
}

int CmnDemoPlayer::sub_1402b0fb0() { return dat_1415681e0->sub_140379540(); }
int CmnDemoPlayer::sub_1402b0fc0() { return dat_1415681e0->sub_1400431a0(); }

// C721: the helper body stays external; the factory forwards int/float.
void CmnDemoPlayer::sub_1402b1060(unsigned int slot, int entry, float value) {
    if (m_actors20[slot]) {
        delete m_actors20[slot];
        m_actors20[slot] = nullptr;
    }
    m_actors20[slot] = XG_NEW CmnDemoActor(static_cast<int>(slot));
    m_actors20[slot]->sub_1402b2f10(entry, value);
}

void CmnDemoPlayer::sub_1402b1180() {
    if (m_loaded550) {
        DemoSystemView* system = dat_1415681e0;
        system->sub_140379360();
        system->sub_140379440();
        m_state554 = 0;
        Clear();
    }
}

} } }
