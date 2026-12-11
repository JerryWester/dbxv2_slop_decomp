#include "XG/Heap.h"
#include <cstring>
#include "Game/Battle/PhotoArtEvent.h"
#include "Game/Common/GameRenderPass.h"

// The original client imports this explicit render-pass specialization's data.
namespace XG {
extern template class RENDERPASS_API Singleton<Game::Common::GameRenderPass>;
}

namespace XG {
namespace Game {
namespace Battle {
extern void* g_1415681f0;
void sub_140361d00(void* handle, int fade_time);
void sub_140363bf0(void* handle);
void sub_140364350(void* manager, int id);
// GUESS: names and argument meanings; implementations external.
extern void* g_141568368;
extern void* g_14157f980;
void sub_140964d90(void* manager, int value);
void sub_14079c4b0(void* manager, int value);

void PhotoArtEvent::sub_14018ca70() {
    if (m_owned198) {
        delete m_owned198;
        m_owned198 = nullptr;
    }
    if (m_owned1a0) {
        delete m_owned1a0;
        m_owned1a0 = nullptr;
    }
    if (m_owned1a8) {
        delete m_owned1a8;
        m_owned1a8 = nullptr;
    }
    if (m_owned1b0) {
        delete m_owned1b0;
        m_owned1b0 = nullptr;
    }
    if (m_owned108) {
        delete m_owned108;
        m_owned108 = nullptr;
    }
    m_ptr20 = nullptr;
    m_ptr28 = nullptr;
    m_ptr0d8 = nullptr;
    if (m_files0d0) {
        ClearCharacterFiles(m_files0d0);
        if (m_files0d0) {
            delete m_files0d0;
            m_files0d0 = nullptr;
        }
    }
    sub_140364350(g_1415681f0, 0x1ab);
    sub_140364350(g_1415681f0, 0x20);
    Common::GameRenderPass* render_pass = Common::GameRenderPass::GetInstancePtr();
    if (render_pass) {
        Common::GameRenderPassStateMgr* manager = render_pass->GetGRPStateMgr();
        if (manager) {
            Common::GameRenderPassState state;
            manager->GetCurrentState(state);
            state.unk48 = 0;
            manager->UpdateState(state);
        }
    }
    sub_140964d90(g_141568368, 0);
    sub_14079c4b0(g_14157f980, 1);
}

extern void* g_141580fd0;
void sub_1407b27f0(void* manager);  // GUESS: registers the event with its photo manager.

PhotoArtEvent::PhotoArtEvent()
    : m_ptr20(nullptr), m_ptr28(nullptr), m_ptr30(nullptr), m_ptr38(nullptr), m_ptr40(nullptr),
      m_value48(0), m_value4c(-1), m_value50(-1), m_value54(0), m_value58(0), m_value5c(0),
      m_value60(0), m_value64(0), m_value68(0), m_value6c(0), m_value70(0), m_value74(0),
      m_value78(-1), m_value7c(-1), m_ptr80(nullptr), m_ptr98(nullptr), m_ptra0(nullptr),
      m_ptra8(nullptr), m_valueb0(-1), m_valueb4(0), m_valueb8(0), m_valuebc(1), m_valuec0(0),
      m_valuec4(0), m_valuec8(-1), m_files0d0(nullptr), m_ptr0d8(nullptr), m_ptr0e0(nullptr),
      m_ptr0e8(nullptr), m_ptr0f0(nullptr), m_value0f8(0), m_value0fc(-1), m_value100(-1),
      m_owned108(nullptr), m_indices110(30), m_value128(0), m_sound130(nullptr),
      m_ptr138(nullptr), m_value140(-1), m_monitor148(0), m_ptr170(nullptr), m_ptr178(nullptr),
      m_value180(0), m_value184(1), m_value188(0), m_value18c(0), m_owned190(nullptr),
      m_owned198(nullptr), m_owned1a0(nullptr), m_owned1a8(nullptr), m_owned1b0(nullptr),
      m_sound1e0(nullptr) {
    memset(m_jobs88, 0, sizeof(m_jobs88));
    m_indices110.clear();
    PhotoArtCollection* collection = new (nullptr, -1, nullptr) PhotoArtCollection(1);
    m_owned190 = collection;
    collection->items.push_back(
        new (nullptr, -1, nullptr) SingletonObj<PhotoData>(new (nullptr, -1, nullptr) PhotoData()));
    sub_1407b27f0(g_141580fd0);
}

PhotoArtEvent::~PhotoArtEvent() {
    sub_14018ca70();
    for (int i = 0; i < 2; ++i) {
        Job::HandlePrefix* job = m_jobs88[i];
        if (job != nullptr) {
            job->Detach();
            m_jobs.remove(job);
            m_jobs88[i] = nullptr;
        }
    }
    m_indices110.clear();
    std::vector<int>().swap(m_indices110);
    if (m_sound130 != nullptr) {
        sub_140361d00(m_sound130, 500);
        sub_140363bf0(m_sound130);
        m_sound130 = nullptr;
    }
    sub_140364350(g_1415681f0, 0x147);
    sub_140363bf0(m_sound1e0);
    m_sound1e0 = nullptr;
    PhotoArtCollection* owned = m_owned190;
    if (owned != nullptr) {
        for (int i = static_cast<int>(owned->items.size()) - 1; i >= 0; --i) {
            PhotoArtOwned* item = owned->items.at(i);
            if (item != nullptr) {
                delete item;
                owned->items.at(i) = nullptr;
            }
        }
        delete owned;
        m_owned190 = nullptr;
    }
}
}  // namespace Battle
}  // namespace Game
}  // namespace XG
