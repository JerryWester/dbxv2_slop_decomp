#include "Game/Corn/Match/SessionSearchInfo.h"
#include <cstring>

// Call-site-only view: no owner layout, provider implementation or original
// API name is asserted beyond the pointer load at +0xb8 and 32-bit result.
class SearchInfoDefaultsProviderView {
public:
    unsigned int Func2C2DB0();  // external observed receiver ABI only
};

struct SearchInfoDefaultsOwnerView {
    unsigned char m_unknown00[0xb8];
    SearchInfoDefaultsProviderView* m_providerb8;
};
extern "C" SearchInfoDefaultsOwnerView* g_141568178;

namespace XG { namespace Game { namespace Corn { namespace Match {

SessionSearchInfo::SessionSearchInfo()
    : m_payload08{}, m_serviceValue30(0) {
    m_serviceValue30 = g_141568178->m_providerb8->Func2C2DB0();
}

SessionSearchInfo::~SessionSearchInfo() {}

SessionSearchInfo& SessionSearchInfo::operator=(const SessionSearchInfo& other) {
    std::memcpy(m_payload08, other.m_payload08, sizeof m_payload08);
    m_serviceValue30 = other.m_serviceValue30;
    return *this;
}

}}}}
