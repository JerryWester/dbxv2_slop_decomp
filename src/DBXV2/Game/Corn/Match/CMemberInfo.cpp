#include "Game/Corn/Match/CMemberInfo.h"
#include <cstring>

namespace XG { namespace Game { namespace Corn { namespace Match {

MemberInfo::~MemberInfo() {}

CMemberInfo::CMemberInfo() {
    m_value08 = 0;
    m_key10 = nullptr;
    m_value18 = 0;
    m_value1c = 0;
    std::memset(&m_profile20, 0, sizeof m_profile20);
    m_value158 = 0;
    m_value160 = 0;
    m_value164 = 0;
    m_value168 = 0;
    m_value170 = 0;
    m_value178 = 0;
    m_value17c = -1;
    m_value180 = 0;
    m_value184 = 0;
    m_value188 = 0;
    m_value18c = 0;
    m_value190 = 0;
}

CMemberInfo::CMemberInfo(const CMemberInfo& other) {
    m_value08 = other.m_value08;
    m_key10 = other.m_key10;
    m_value18 = other.m_value18;
    m_value1c = other.m_value1c;
    std::strncpy(m_profile20.name, other.m_profile20.name, sizeof m_profile20.name);
    m_profile20.name[sizeof m_profile20.name - 1] = '\0';
    std::memcpy(m_profile20.opaque, other.m_profile20.opaque, sizeof m_profile20.opaque);
    m_value158 = other.m_value158;
    m_value160 = other.m_value160;
    m_value164 = other.m_value164;
    m_value168 = other.m_value168;
    m_value170 = other.m_value170;
    m_value178 = other.m_value178;
    m_value17c = other.m_value17c;
    m_value180 = other.m_value180;
    m_value184 = other.m_value184;
    m_value188 = other.m_value188;
    m_value18c = other.m_value18c;
    m_value190 = other.m_value190;
}

CMemberInfo::~CMemberInfo() {}

}}}}
