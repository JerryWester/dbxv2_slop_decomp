#pragma once
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

class Mob;

// RTTI MobActionVibration (vtable 0x140f6d8c8, 1 slot, 0x30 bytes):
// owned by Mob at +0x11b0 (MobBadStatus::m_obj200 / MobObj11B0). Maps
// MobAction state transitions and explicit triggers to controller-vibration
// entries from the battle resource table (dat_141568318 + 0x48), firing
// MobState4E8::Func1F6370 after the entry's delay elapses. GUESS: method
// and field names.
class MobActionVibration {
public:
    MobActionVibration();             // 0x140101950
    virtual ~MobActionVibration() {}  // deleting 0x140101980

    void StartExtra(Mob* mob, int index);  // 0x1401019c0
    void Start42(Mob* mob);                // 0x140101a30
    void Update(Mob* mob);                 // 0x140101aa0
    void MapState(Mob* mob, int* state);   // 0x140101b90

    int m_state08;       // +0x08
    int m_prevState0c;   // +0x0c
    int m_extra10;       // +0x10 (init 0x32)
    int m_unknown14;     // +0x14
    int m_unknown18;     // +0x18
    int m_active1c;      // +0x1c
    float m_timer20;     // +0x20
    float m_delay24;     // +0x24
    float m_duration28;  // +0x28
    int m_strength2c;    // +0x2c
};
static_assert(sizeof(MobActionVibration) == 0x30, "MobActionVibration size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
