#include "Game/Battle/NeSystemLock.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemLockNtc::CPacketSystemLockNtc(const SystemLockData* data)
    : NetPacketBase(data, sizeof(SystemLockData)) {
}

CPacketSystemLockReq::CPacketSystemLockReq(const SystemLockData* data)
    : NetPacketBase(data, sizeof(SystemLockData)) {
}

// External to event vf04; inlined within this packet TU (#923).
CPacketSystemLockNtc::~CPacketSystemLockNtc() {
}

CPacketSystemLockReq::~CPacketSystemLockReq() {
}

CPacketSystemLockNtc* CPacketSystemLockNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemLockNtc(data, size);
}

CPacketSystemLockReq* CPacketSystemLockReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemLockReq(data, size);
}

// Validates a received payload: the type bytes agree, both sides name at
// least one slot, and every slot is -1 or a battle slot.
int CPacketSystemLockNtc::vf01() {
    int type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) {
        return 0;
    }
    int sub_type = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != sub_type) {
        return 0;
    }
    const SystemLockData* data = static_cast<const SystemLockData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_first08[0] < 0 && data->m_first08[1] < 0) {
        return 0;
    }
    if (data->m_second0a[0] < 0 && data->m_second0a[1] < 0) {
        return 0;
    }
    for (int i = 0; i < 2; ++i) {
        if (data->m_first08[i] < -1 || data->m_first08[i] >= 14) {
            return 0;
        }
        if (data->m_second0a[i] < -1 || data->m_second0a[i] >= 14) {
            return 0;
        }
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
