#include "Game/Battle/NeMasterExit.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketMasterExit::CPacketMasterExit(const MasterExitData* data)
    : NetPacketBase(data, sizeof(MasterExitData)) {
}

CPacketMasterExitCompare::CPacketMasterExitCompare(const MasterExitCompareData* data)
    : NetPacketBase(data, sizeof(MasterExitCompareData)) {
}

CPacketMasterInfo::CPacketMasterInfo(const MasterInfoData* data)
    : NetPacketBase(data, sizeof(MasterInfoData)) {
}

// External to event senders; inlined within this packet TU (#925).
CPacketMasterExit::~CPacketMasterExit() {
}

CPacketMasterExitCompare::~CPacketMasterExitCompare() {
}

CPacketMasterInfo::~CPacketMasterInfo() {
}

CPacketMasterExit* CPacketMasterExit::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterExit(data, size);
}

CPacketMasterExitCompare* CPacketMasterExitCompare::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterExitCompare(data, size);
}

CPacketMasterInfo* CPacketMasterInfo::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterInfo(data, size);
}

// GUESS: an inlined helper: the payload head agrees with the packet's types.
inline int IsHeadValid(NetPacketBase* packet) {
    int type = static_cast<const NetPacketHead*>(packet->m_data08)->m_type00;
    if (packet->GetType() != type) {
        return 0;
    }
    int sub_type = static_cast<const NetPacketHead*>(packet->m_data08)->m_unknown01;
    if (packet->GetSubType() != sub_type) {
        return 0;
    }
    return 1;
}

// Validates a received payload.
int CPacketMasterExit::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const MasterExitData* data = static_cast<const MasterExitData*>(GetData());
    if (data == nullptr || data->m_result08 >= 2) {
        return 0;
    }
    return 1;
}

// GUESS: inlined float classification helpers. IsNan reads the bits through a
// reference: with a copied value retail's single register load is not
// reproduced.
inline bool IsNan(float value) {
    const unsigned int& bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0;
}

inline bool IsInfinite(float value) {
    const unsigned int& bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}

// Validates a received payload: the time must be a number and not negative.
int CPacketMasterInfo::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const MasterInfoData* data = static_cast<const MasterInfoData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    float time = data->m_time08;
    if (IsNan(time) || IsInfinite(time) || !(time >= 0.0f)) {
        return 0;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
