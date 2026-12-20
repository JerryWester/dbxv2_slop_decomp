#include "Game/Battle/MobStatsB0.h"
#include <cstring>
#include <type_traits>

namespace XG { namespace Game { namespace Battle {

static_assert(std::is_trivially_copyable<MobStatsB0>::value, "stat view stays trivial");
static_assert(std::is_trivial<MobStatsB0>::value, "no implicit initialization changes");

void MobStatsB0::ResetAdditive() {
    std::memset(this, 0, sizeof(*this));
}

void MobStatsB0::ResetMultiplicative() {
    std::memset(this, 0, offsetof(MobStatsB0, m_factor054));
    m_recoverable058 = 0.0f;
    m_value05c = 0.0f;
    m_unknown064[0] = 0;
    m_unknown064[1] = 0;
    m_unknown064[2] = 0;
    m_unknown064[3] = 0;
    m_base78 = 0;
    m_base7c = 0;
    m_awoken80 = 0;
    m_awoken84 = 0;
    m_unknown0a8[0] = 0;
    m_unknown0a8[1] = 0;
    m_hp0bc = 0.0f;
    m_unknown0e0[0] = 0;
    m_unknown0e0[1] = 0;
    m_unknown0f4 = 0;
    m_unknown0f8 = 0;
    m_unknown114[0] = 0;
    m_unknown114[1] = 0;
    m_unknown114[2] = 0;
    m_unknown114[3] = 0;
    m_unknown114[4] = 0;
    m_unknown170 = 0;
    std::memset(m_unknown178, 0, sizeof(m_unknown178));
    std::memset(reinterpret_cast<unsigned char*>(this) + offsetof(MobStatsB0, m_partner300),
                0, sizeof(*this) - offsetof(MobStatsB0, m_partner300));
    m_factor054 = 1.0f;
    m_factor060 = 1.0f;
    m_factor074 = 1.0f;
    m_factor088 = 1.0f;
    m_factor08c = 1.0f;
    m_factor090 = 1.0f;
    m_factor094 = 1.0f;
    m_factor098 = 1.0f;
    m_factor09c = 1.0f;
    m_factor0a0 = 1.0f;
    m_factor0a4 = 1.0f;
    m_factor0b0 = 1.0f;
    m_factor0b4 = 1.0f;
    m_factor0b8 = 1.0f;
    m_factor0c0 = 1.0f;
    m_factor0c4 = 1.0f;
    m_factor0c8 = 1.0f;
    m_factor0cc = 1.0f;
    m_factor0d0 = 1.0f;
    m_factor0d4 = 1.0f;
    m_factor0d8 = 1.0f;
    m_factor0dc = 1.0f;
    m_factor0e8 = 1.0f;
    m_factor0ec = 1.0f;
    m_factor0f0 = 1.0f;
    m_factor0fc = 1.0f;
    m_factor100 = 1.0f;
    m_factor104 = 1.0f;
    m_factor108 = 1.0f;
    m_factor10c = 1.0f;
    m_factor110 = 1.0f;
    m_factor128 = 1.0f;
    m_factor12c = 1.0f;
    m_factor130 = 1.0f;
    m_factor134 = 1.0f;
    m_factor138 = 1.0f;
    m_factor13c = 1.0f;
    m_factor140 = 1.0f;
    m_factor144 = 1.0f;
    m_factor148 = 1.0f;
    m_factor14c = 1.0f;
    m_factor150 = 1.0f;
    m_factor154 = 1.0f;
    m_factor158 = 1.0f;
    m_factor15c = 1.0f;
    m_factor160 = 1.0f;
    m_factor164 = 1.0f;
    m_factor168 = 1.0f;
    m_factor16c = 1.0f;
    m_factor174 = 1.0f;
    m_factor2fc = 1.0f;
}

} } }
