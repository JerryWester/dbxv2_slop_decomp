#include "XG/Heap.h"
#include "Game/Battle/PhotoArtEvent.h"

namespace XG {
namespace Game {
namespace Battle {
extern void* g_1415681f0;
void sub_140361d00(void* handle, int fade_time);
void sub_140363bf0(void* handle);
void sub_140364350(void* manager, int id);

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
