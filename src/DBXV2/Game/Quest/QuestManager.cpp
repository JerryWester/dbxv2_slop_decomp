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
