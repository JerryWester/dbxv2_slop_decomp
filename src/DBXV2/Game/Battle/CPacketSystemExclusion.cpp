#include "Game/Battle/CPacketSystemExclusion.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketSystemExclusionNtc::CPacketSystemExclusionNtc(const void* data)
    : NetPacketBase(data, 0xc) {}
CPacketSystemExclusionReq::CPacketSystemExclusionReq(const void* data)
    : NetPacketBase(data, 0xc) {}
CPacketSystemExclusionNtc::~CPacketSystemExclusionNtc() {}
CPacketSystemExclusionReq::~CPacketSystemExclusionReq() {}

CPacketSystemExclusionNtc* CPacketSystemExclusionNtc::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemExclusionNtc(data, size);
}
CPacketSystemExclusionReq* CPacketSystemExclusionReq::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketSystemExclusionReq(data, size);
}

int CPacketSystemExclusionNtc::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int subtype = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != subtype) return 0;
    const SystemExclusionData* data = static_cast<const SystemExclusionData*>(GetData());
    if (data == nullptr) return 0;
    if (data->m_value08 >= 2u) return 0;
    if (data->m_value0a >= 3u) return 0;
    if (static_cast<unsigned char>(data->m_session0b + 1) > 14u) return 0;
    return 1;
}

int CPacketSystemExclusionReq::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int subtype = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != subtype) return 0;
    const SystemExclusionData* data = static_cast<const SystemExclusionData*>(GetData());
    if (data == nullptr) return 0;
    if (data->m_value08 != 1u) return 0;
    if (data->m_value0a > 1u) return 0;
    return 1;
}

}}}
