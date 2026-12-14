#include "Game/Battle/CPacketSystemCombination.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemCombinationNtc::CPacketSystemCombinationNtc(const void* data)
    : NetPacketBase(data, 0x7c) {}

CPacketSystemCombinationReq::CPacketSystemCombinationReq(const void* data)
    : NetPacketBase(data, 0x7c) {}

CPacketSystemCombinationNtc::~CPacketSystemCombinationNtc() {}
CPacketSystemCombinationReq::~CPacketSystemCombinationReq() {}

CPacketSystemCombinationNtc* CPacketSystemCombinationNtc::Create(const void* data, int size) {
    if (!data) return nullptr;
    return XG_NEW CPacketSystemCombinationNtc(data, size);
}

CPacketSystemCombinationReq* CPacketSystemCombinationReq::Create(const void* data, int size) {
    if (!data) return nullptr;
    return XG_NEW CPacketSystemCombinationReq(data, size);
}

// Both overrides fold into the same native body. Each byte is captured
// before its corresponding virtual call.
int CPacketSystemCombinationNtc::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int subtype = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != subtype) return 0;
    if (GetData() == nullptr) return 0;
    return 1;
}

int CPacketSystemCombinationReq::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int subtype = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != subtype) return 0;
    if (GetData() == nullptr) return 0;
    return 1;
}

}}}
