#include "Game/Agent/Client/NonRealTimeObserver.h"
#include <cstring>

namespace XG { namespace Game { namespace Agent { namespace Client {
inline void NrtChoicePayload::Initialize() {
    m_word58 = 0;
    std::memset(this, 0, 0x56);
}
NrtChoiceRecord::NrtChoiceRecord() {
    m_flag93 = 0;
    m_key98.Set(0);
    m_ida8 = ~std::uint64_t(0);
    m_wordb0 = 0;
    m_wordb8 = 0;
    m_wordc0 = 0;
    m_flag11 = 0;
    m_unknown00[0] = 0;
    m_payloadc8.Initialize();
    m_status124 = 99;
}

inline void NrtChoicePayload::Assign(const NrtChoicePayload& other) {
    if (this == &other) return;
    std::memcpy(m_head00, other.m_head00, sizeof(m_head00));
    m_word18 = other.m_word18;
    m_word1c = other.m_word1c;
    std::memcpy(m_data1e, other.m_data1e, sizeof(m_data1e));
    m_word4e = other.m_word4e;
    m_word50 = other.m_word50;
    m_word54 = other.m_word54;
    m_word58 = other.m_word58;
}

NrtChoiceRecord& NrtChoiceRecord::Assign(const NrtChoiceRecord& other) {
    if (this != &other) {
        AssignPrefix(other);
        m_payloadc8.Assign(other.m_payloadc8);
        m_status124 = other.m_status124;
    }
    return *this;
}
int NrtChoiceRecord::IsUnavailableA() const {
    return static_cast<unsigned int>(m_status124) - 10u <= 4u;
}
int NrtChoiceRecord::IsUnavailableB() const { return m_status124 == 99; }
}}}}
