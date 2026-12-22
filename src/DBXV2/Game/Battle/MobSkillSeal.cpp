#include "Game/Battle/MobSkillSeal.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {

const float kFixedPerSecond = 60.0f * 65536.0f;

}  // namespace

// 0x140114e60
MobSkillSeal::MobSkillSeal(Mob* mob) : m_mob00(mob), m_paused74(0) {
    ResetInline();
}

MobSkillSeal::~MobSkillSeal() {}

// 0x140114f10
int MobSkillSeal::GetId(int slot) const {
    if (slot < 0 || slot >= sizeof(m_entries08) / sizeof(m_entries08[0])) {
        return 0;
    }
    return m_entries08[slot].m_id04;
}

// 0x140114f30
int MobSkillSeal::IsSealed(int slot) const {
    if (slot >= 0 && slot < sizeof(m_entries08) / sizeof(m_entries08[0]) && m_entries08[slot].m_time00 > 0) {
        return 1;
    }
    return 0;
}

// 0x140114f50
int MobSkillSeal::HasJustEnded(int slot) const {
    if (slot < 0 || slot >= sizeof(m_entries08) / sizeof(m_entries08[0])) {
        return 0;
    }
    return m_entries08[slot].m_ended08;
}

// 0x140114f70
void MobSkillSeal::Pause() {
    m_paused74 = 1;
}

__forceinline void MobSkillSeal::ResetInline() {
    for (int i = 0; i < sizeof(m_entries08) / sizeof(m_entries08[0]); ++i) {
        m_entries08[i].m_time00 = 0;
        m_entries08[i].m_id04 = -1;
        m_entries08[i].m_ended08 = 0;
    }
    m_paused74 = 0;
}

// 0x140114f80
void MobSkillSeal::Reset() {
    ResetInline();
}

// 0x140115010
void MobSkillSeal::Release(int slot) {
    if (slot >= 0 && slot < sizeof(m_entries08) / sizeof(m_entries08[0])) {
        m_entries08[slot].m_time00 = 0;
        m_entries08[slot].m_id04 = -1;
        m_entries08[slot].m_ended08 = 0;
    }
}

// 0x140115040
void MobSkillSeal::Resume() {
    m_paused74 = 0;
}

// 0x140115050
void MobSkillSeal::Seal(int slot, float seconds, int id) {
    if (slot >= 0 && slot < sizeof(m_entries08) / sizeof(m_entries08[0])) {
        m_entries08[slot].m_time00 = static_cast<unsigned int>(seconds * kFixedPerSecond);
        m_entries08[slot].m_id04 = id;
    }
}

// 0x140115080
void MobSkillSeal::Update(float seconds) {
    if (m_paused74 != 0) {
        return;
    }
    for (int i = 0; i < sizeof(m_entries08) / sizeof(m_entries08[0]); ++i) {
        int ended = 0;
        if (m_entries08[i].m_time00 > 0) {
            m_entries08[i].m_time00 -= static_cast<unsigned int>(seconds * kFixedPerSecond);
            if (m_entries08[i].m_time00 <= 0) {
                m_entries08[i].m_time00 = 0;
                ended = 1;
            }
        }
        m_entries08[i].m_ended08 = ended;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
