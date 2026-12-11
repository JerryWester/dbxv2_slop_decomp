#include "Game/Quest/QuestManager.h"

namespace XG {
namespace Game {
namespace Quest {

struct QuestSoundObj {
    void Stop(int a, int b);  // sub_140363f80
};

struct QuestSoundHandle {
    QuestSoundObj* GetObj();  // sub_140361260
};

extern void sub_140363290(int* out_status, void* handle);

static inline void ClearSlot(QuestSlotEntry& slot) {
    if (slot.ptr != nullptr) {
        delete slot.ptr;
        slot.ptr = nullptr;
    }
    slot.unk08 = -1;
    slot.unk10 = 0;
}

QuestManager::QuestManager()
    : m_sub20(0x13, nullptr),
      m_sub38(2, nullptr),
      m_sub50(4, nullptr),
      m_sub68(3, nullptr),
      m_unk88(nullptr),
      m_unk90(nullptr),
      m_unk98(nullptr),
      m_unka0(nullptr),
      m_unka8(-1),
      m_unkb0(nullptr),
      m_unkb8(nullptr),
      m_unkc0(0),
      m_unkc8(nullptr),
      m_unkd0(nullptr),
      m_unk3d8(nullptr),
      m_unk3e0(0),
      m_unk3e4(-1),
      m_unk3e8(-1),
      m_unk440(nullptr),
      m_unk448(-1),
      m_ids44c(),
      m_ids458(),
      m_unk468(nullptr),
      m_unk470(1),
      m_unk490(0),
      m_unk8f0(0),
      m_unkb70(nullptr),
      m_monitor(0),
      m_sound_ba0(nullptr),
      m_unkba8(0) {
    for (int i = 0; i < 3; ++i) {
        m_ids44c[i] = -1;
        m_ids458[i] = -1;
    }
    for (int i = 0; i < 7; ++i) {
        m_slots498[i].ptr = new (nullptr, -1, nullptr) QuestSlotObj();
    }
    for (int i = 0; i < 2; ++i) {
        m_slots540[i].ptr = new (nullptr, -1, nullptr) QuestSlotObj();
    }
    for (int i = 0; i < 20; ++i) {
        m_slots570[i].ptr = new (nullptr, -1, nullptr) QuestSlotObj();
    }
    for (int i = 0; i < 50; ++i) {
        m_ptrs760[i] = nullptr;
    }
    m_slota30.Reset();
    SetMode(1);
}

QuestManager::~QuestManager() {
    for (int i = 0; i < 7; ++i) {
        ClearSlot(m_slots498[i]);
    }
    for (int i = 0; i < 2; ++i) {
        ClearSlot(m_slots540[i]);
    }
    for (int i = 0; i < 20; ++i) {
        ClearSlot(m_slots570[i]);
    }
    Finalize();
    if (m_sound_ba0 != nullptr) {
        int status = 0;
        sub_140363290(&status, m_sound_ba0);
        if (status != 0) {
            static_cast<QuestSoundHandle*>(m_sound_ba0)->GetObj()->Stop(0, 0);
        }
    }
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
