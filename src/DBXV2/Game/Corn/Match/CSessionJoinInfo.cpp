#include "Game/Corn/Match/CSessionJoinInfo.h"
#include <cstring>

namespace XG { namespace Game { namespace Corn { namespace Match {

SessionJoinInfo::~SessionJoinInfo() {}

CSessionJoinInfo::CSessionJoinInfo()
    : m_value08(nullptr), m_value10(0), m_value14(0),
      m_value18(0), m_kind20(0) {
    std::memset(m_payload24, 0, sizeof m_payload24);
}

CSessionJoinInfo::CSessionJoinInfo(void* value08, unsigned int value10)
    : m_value08(value08), m_value10(value10), m_value14(0),
      m_value18(0), m_kind20(0) {
    std::memset(m_payload24, 0, sizeof m_payload24);
}

CSessionJoinInfo& CSessionJoinInfo::operator=(const CSessionJoinInfo& other) {
    m_value08 = other.m_value08;
    m_value10 = other.m_value10;
    m_value14 = other.m_value14;
    m_value18 = other.m_value18;
    m_kind20 = other.m_kind20;
    std::memcpy(m_payload24, other.m_payload24, sizeof m_payload24);
    return *this;
}

CSessionJoinInfo* CSessionJoinInfo::CreateFromPayload(const void* payload) {
    CSessionJoinInfo* info = XG_NEW CSessionJoinInfo();
    std::memcpy(info->m_payload24, payload, sizeof info->m_payload24);
    info->m_kind20 = 1;
    return info;
}

CSessionJoinInfo* CSessionJoinInfo::CreateFromValues(void* value08, unsigned int value10) {
    return XG_NEW CSessionJoinInfo(value08, value10);
}

}}}}
