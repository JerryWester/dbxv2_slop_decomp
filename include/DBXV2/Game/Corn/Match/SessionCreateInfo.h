#pragma once
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

// 0x48-byte polymorphic parameter block. The 60-byte payload has no
// recovered field schema; the four final padding bytes are not copied.
class SessionCreateInfo {
public:
    SessionCreateInfo();
    virtual ~SessionCreateInfo();
    SessionCreateInfo& operator=(const SessionCreateInfo& other);

private:
    unsigned char m_payload08[60];
};

static_assert(sizeof(SessionCreateInfo) == 0x48, "session-create info extent");

}}}}
