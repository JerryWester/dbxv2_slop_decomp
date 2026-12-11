#include "Game/Battle/TrainingEvent.h"
#include "XG/Heap.h"

#include <cstring>

namespace XG {
namespace Game {
namespace Battle {

extern void* g_1415681f0;
extern void sub_140361d00(void* handle, int fade_ms);
extern void sub_140363bf0(void* handle);
extern void sub_140364350(void* mgr, int id);

TrainingEvent::TrainingEvent()
    : m_unk20(nullptr),
      m_unk28(nullptr),
      m_unk30(nullptr),
      m_unk38(nullptr),
      m_unk40(nullptr),
      m_unk48(0),
      m_unk4c(-1),
      m_unk50(-1),
      m_unk54(0),
      m_unk58(0),
      m_unk5c(0),
      m_unk60(0),
      m_unk64(0),
      m_unk68(0),
      m_unk6c(0),
      m_unk70(0),
      m_unk74(0),
      m_unk78(-1),
      m_unk7c(-1),
      m_unk80(nullptr),
      m_unk98(nullptr),
      m_unka0(nullptr),
      m_unka8(3),
      m_unkac(-1),
      m_unkb0(nullptr),
      m_unkb8(0),
      m_unkbc(-1),
      m_char_files(nullptr),
      m_unkc8(nullptr),
      m_unkd0(nullptr),
      m_unkd8(nullptr),
      m_unke0(0),
      m_unke4(-1),
      m_unke8(-1),
      m_unkf0(nullptr),
      m_vecf8(30),
      m_unk110(0),
      m_sound118(nullptr),
      m_unk120(nullptr),
      m_unk128(-1),
      m_monitor(0) {
    memset(m_jobs88, 0, sizeof(m_jobs88));
    m_vecf8.clear();
}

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
        Job::HandlePrefix* job = m_jobs88[i];
        if (job != nullptr) {
            job->Detach();
            m_jobs.remove(job);
            m_jobs88[i] = nullptr;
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
