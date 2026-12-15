#include "Game/Corn/Match/SessionCreateInfo.h"
#include <cstring>

namespace XG { namespace Game { namespace Corn { namespace Match {

SessionCreateInfo::SessionCreateInfo()
{
    std::memset(reinterpret_cast<unsigned char*>(this) + 8, 0, 60);
}

SessionCreateInfo::~SessionCreateInfo() {}

SessionCreateInfo& SessionCreateInfo::operator=(const SessionCreateInfo& other) {
    std::memcpy(reinterpret_cast<unsigned char*>(this) + 8,
                reinterpret_cast<const unsigned char*>(&other) + 8, 60);
    return *this;
}

}}}}
