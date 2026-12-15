#pragma once
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Corn { namespace Match {

// 0x48-byte polymorphic parameter block with fifteen independent 32-bit cells.
// Neutral field labels: original names and signedness remain unknown.
// The four final padding bytes are not copied.
class SessionCreateInfo {
public:
    SessionCreateInfo();
    virtual ~SessionCreateInfo();
    SessionCreateInfo& operator=(const SessionCreateInfo& other);

private:
    unsigned int m_kind08;
    unsigned int m_input0c;
    unsigned int m_value10;
    unsigned int m_value14;
    unsigned int m_value18;
    unsigned int m_value1c;
    unsigned int m_value20;
    unsigned int m_value24;
    unsigned int m_value28;
    unsigned int m_value2c;
    unsigned int m_value30;
    unsigned int m_value34;
    unsigned int m_value38;
    unsigned int m_value3c;
    unsigned int m_value40;
};

static_assert(sizeof(SessionCreateInfo) == 0x48, "session-create info extent");

}}}}
