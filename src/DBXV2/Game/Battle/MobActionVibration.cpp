// XG::Game::Battle::MobActionVibration
#include "Game/Battle/MobActionVibration.h"

#include "Game/Battle/Mob.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Common {
float GetFrameDelta();  // 0x1402a70b0
}  // namespace Common

namespace Battle {

struct VibrationEntry {
    unsigned short m_delay00;     // +0x00 (frames)
    unsigned short m_pad02;       // +0x02
    unsigned short m_duration04;  // +0x04 (frames)
    unsigned short m_pad06;       // +0x06
    int m_strength08;             // +0x08
};

struct VibrationTable {
    VibrationEntry* Find(int id);  // sub_140195f00
};

class VibrationResourceOwner : public XG::Singleton<VibrationResourceOwner> {
public:
    VibrationTable* GetTable48() const { return m_table48; }
    unsigned char m_pad00[0x40];
    VibrationTable* m_table48;
};

static __forceinline void ApplyVibration(MobActionVibration* self, int delay,
                                         int duration, int strength) {
    self->m_active1c = 1;
    self->m_timer20 = 0.0f;
    self->m_delay24 = static_cast<float>(delay) * (1.0f / 60.0f);
    self->m_duration28 = static_cast<float>(duration) * (1.0f / 60.0f);
    self->m_strength2c = strength;
}

MobActionVibration::MobActionVibration()
    : m_state08(0),
      m_prevState0c(0),
      m_extra10(0x32),
      m_unknown14(0),
      m_unknown18(0),
      m_active1c(0),
      m_timer20(0.0f),
      m_delay24(0.0f),
      m_duration28(0.0f),
      m_strength2c(0) {}

void MobActionVibration::StartExtra(Mob* mob, int index) {
    (void)mob;
    int id = index + 0x33;
    m_extra10 = id;
    if (id >= 0x48) {
        return;
    }
    VibrationEntry* entry = VibrationResourceOwner::GetInstancePtr()->GetTable48()->Find(id);
    if (entry != nullptr) {
        ApplyVibration(this, entry->m_delay00, entry->m_duration04, entry->m_strength08);
    }
}

void MobActionVibration::Start42(Mob* mob) {
    (void)mob;
    VibrationEntry* entry = VibrationResourceOwner::GetInstancePtr()->GetTable48()->Find(0x42);
    if (entry != nullptr) {
        ApplyVibration(this, entry->m_delay00, entry->m_duration04, entry->m_strength08);
    }
}

void MobActionVibration::Update(Mob* mob) {
    if (m_active1c != 0) {
        m_timer20 += Common::GetFrameDelta();
        if (m_timer20 > m_delay24) {
            mob->GetState4e8()->Func1F6370(m_strength2c, m_duration28);
            m_active1c = 0;
            m_timer20 = 0.0f;
        }
    }
    m_state08 = mob->GetSub11d0().m_state3f0;
    MapState(mob, &m_state08);
    if (m_state08 != m_prevState0c && m_state08 < 0x32) {
        VibrationEntry* entry = VibrationResourceOwner::GetInstancePtr()->GetTable48()->Find(m_state08);
        if (entry != nullptr) {
            ApplyVibration(this, entry->m_delay00, entry->m_duration04, entry->m_strength08);
        }
    }
    m_prevState0c = m_state08;
}

void MobActionVibration::MapState(Mob* mob, int* state) {
    switch (*state) {
    case 0x01: *state = 0x01; break;
    case 0x02:
    case 0x0c: *state = 0x02; break;
    case 0x03: *state = 0x03; break;
    case 0x04: *state = 0x04; break;
    case 0x05: *state = 0x05; break;
    case 0x06: *state = 0x06; break;
    case 0x09: *state = 0x08; break;
    case 0x08:
    case 0x0b: *state = 0x07; break;
    case 0x0d: *state = 0x09; break;
    case 0x0e:
        *state = 0x0a;
        switch (mob->GetLevel()) {
        case 0x4c:
        case 0x4d:
            break;
        default:
            *state = 0;
            break;
        }
        break;
    case 0x0f: *state = 0x0b; break;
    case 0x10: *state = 0x0c; break;
    case 0x11: *state = 0x0d; break;
    case 0x12: *state = 0x0e; break;
    case 0x13: *state = 0x0f; break;
    case 0x14: *state = 0x10; break;
    case 0x15: *state = 0x11; break;
    case 0x16: *state = 0x12; break;
    case 0x17: *state = 0x13; break;
    case 0x1f: *state = 0x14; break;
    case 0x20: *state = 0x15; break;
    case 0x21: *state = 0x16; break;
    case 0x22: *state = 0x17; break;
    case 0x23: *state = 0x18; break;
    case 0x24: *state = 0x19; break;
    case 0x26: *state = 0x1a; break;
    case 0x27: *state = 0x1b; break;
    case 0x28: *state = 0x1c; break;
    case 0x29: *state = 0x1d; break;
    case 0x2a: *state = 0x1e; break;
    case 0x2b:
    case 0x2c:
    case 0x2d: *state = 0x1f; break;
    case 0x2e: *state = 0x20; break;
    case 0x2f: *state = 0x21; break;
    case 0x33: *state = 0x22; break;
    case 0x34: *state = 0x23; break;
    case 0x35: *state = 0x24; break;
    case 0x36: *state = 0x25; break;
    case 0x37: *state = 0x26; break;
    case 0x38: *state = 0x27; break;
    case 0x39: *state = 0x28; break;
    case 0x3a: *state = 0x29; break;
    case 0x3b: *state = 0x2a; break;
    case 0x3c: *state = 0x2b; break;
    case 0x3d: *state = 0x2c; break;
    case 0x3e: *state = 0x2d; break;
    case 0x3f: *state = 0x2e; break;
    case 0x40: *state = 0x2f; break;
    case 0x41: *state = 0x30; break;
    case 0x42:
    case 0x55: *state = 0x31; break;
    default:
        *state = 0;
        break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
