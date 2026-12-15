#include "Game/Corn/Match/SessionCreateInfo.h"
#include <cstring>

namespace XG { namespace Game { namespace Corn { namespace Match {

SessionCreateInfo::SessionCreateInfo()
    : m_payload08{} {}

SessionCreateInfo::~SessionCreateInfo() {}

SessionCreateInfo& SessionCreateInfo::operator=(const SessionCreateInfo& other) {
    std::memcpy(m_payload08, other.m_payload08, sizeof m_payload08);
    return *this;
}

}}}}
