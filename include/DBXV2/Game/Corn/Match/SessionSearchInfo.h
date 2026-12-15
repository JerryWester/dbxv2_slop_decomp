#pragma once
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

// 0x38-byte search parameter block; the payload's original field schema and
// the final service-derived value's meaning are not recovered.
class SessionSearchInfo {
public:
    SessionSearchInfo();
    virtual ~SessionSearchInfo();
    SessionSearchInfo& operator=(const SessionSearchInfo& other);

private:
    unsigned char m_payload08[40];
    unsigned int m_serviceValue30;
};

static_assert(sizeof(SessionSearchInfo) == 0x38, "session-search info extent");

}}}}
