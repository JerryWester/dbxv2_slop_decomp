#include "Game/Battle/TrainingEvent.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

extern void* g_1415681f0;
extern void sub_140361d00(void* handle, int fade_ms);
extern void sub_140363bf0(void* handle);
extern void sub_140364350(void* mgr, int id);

TrainingEvent::~TrainingEvent() {
    if (m_unkf0 != nullptr) {
        delete m_unkf0;
        m_unkf0 = nullptr;
    }
    m_unk20 = nullptr;
    m_unk28 = nullptr;
    m_unkc8 = nullptr;
    if (m_char_files != nullptr) {
        ClearCharacterFiles(m_char_files);
        if (m_char_files != nullptr) {
            delete m_char_files;
            m_char_files = nullptr;
        }
    }
    for (int i = 0; i < 2; ++i) {
        ao::SysMsgListener* listener = m_objs88[i];
        if (listener != nullptr) {
            listener->OnDetach();
            m_listeners.m_list.remove(listener);
            m_objs88[i] = nullptr;
        }
    }
    m_vecf8.clear();
    std::vector<int>().swap(m_vecf8);
    if (m_sound118 != nullptr) {
        sub_140361d00(m_sound118, 500);
        sub_140363bf0(m_sound118);
        m_sound118 = nullptr;
    }
    sub_140364350(g_1415681f0, 0x147);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
