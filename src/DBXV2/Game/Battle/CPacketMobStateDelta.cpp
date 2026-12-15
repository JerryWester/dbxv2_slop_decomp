#include "Game/Battle/CPacketMobStateDelta.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

CPacketMobStateDelta::CPacketMobStateDelta(const void* data, int size)
    : NetPacketBase(data, size) {}

CPacketMobStateDelta::~CPacketMobStateDelta() {}

CPacketMobStateDelta* CPacketMobStateDelta::Create(const void* data, int size) {
    if (data == nullptr) return nullptr;
    return XG_NEW CPacketMobStateDelta(data, size);
}

int CPacketMobStateDelta::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) return 0;
    int sub_type = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != sub_type) return 0;
    const MobStateDeltaPrefix* data = static_cast<const MobStateDeltaPrefix*>(GetData());
    if (data == nullptr) return 0;
    if (static_cast<unsigned int>(data->m_head.m_sequence04) <= data->m_value08) return 0;
    return 1;
}

}}}
