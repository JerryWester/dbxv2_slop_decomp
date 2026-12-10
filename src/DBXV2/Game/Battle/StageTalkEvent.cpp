#include "XG/Heap.h"
#include "Game/Battle/StageTalkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

extern void* g_1415681f0;
void sub_140361d00(void* effect, int param);
void sub_140363bf0(void* effect);
void sub_140364350(void* mgr, int id);
void sub_1401915a0(StageTalkEvent* self);

StageTalkEvent::~StageTalkEvent() {
    if (m_unk128) {
        delete m_unk128;
        m_unk128 = nullptr;
    }
    if (m_char_files) {
        ClearCharacterFiles(m_char_files);
        if (m_char_files) {
            delete m_char_files;
            m_char_files = nullptr;
        }
    }
    void* mgr = g_1415681f0;
    if (mgr) {
        if (m_effect) {
            sub_140361d00(m_effect, 500);
            sub_140363bf0(m_effect);
            m_effect = nullptr;
        }
        sub_140364350(mgr, 0x1aa);
    }
    m_vec110.clear();
    std::vector<Entry12>().swap(m_vec110);
    sub_1401915a0(this);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
