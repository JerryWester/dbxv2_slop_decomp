#include "Game/Battle/CPacketDbAction.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: inlined helpers, as in CPacketUltComb.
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

inline bool IsNan(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0;
}

inline bool IsInfinite(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}

CPacketDbActionNtc::CPacketDbActionNtc(const DbActionNtcData* data) : NetPacketBase(data, 0x1c) {
}

CPacketDbActionNtc::~CPacketDbActionNtc() {
}

CPacketDbActionNtc* CPacketDbActionNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketDbActionNtc(data, size);
}

int CPacketDbActionNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const DbActionNtcData* data = static_cast<const DbActionNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_action0a >= 7) {
        return 0;
    }
    if (data->m_kind0b >= 5) {
        return 0;
    }
    if (data->m_player08 >= 14) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[0])) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[1])) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[2])) {
        return 0;
    }
    return 1;
}

CPacketDbActionReq::CPacketDbActionReq(const DbActionReqData* data) : NetPacketBase(data, 0x1c) {
}

CPacketDbActionReq::~CPacketDbActionReq() {
}

CPacketDbActionReq* CPacketDbActionReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketDbActionReq(data, size);
}

int CPacketDbActionReq::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const DbActionReqData* data = static_cast<const DbActionReqData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_action0a >= 7) {
        return 0;
    }
    if (data->m_kind0b >= 5) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[0])) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[1])) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[2])) {
        return 0;
    }
    return 1;
}

CPacketDbState::CPacketDbState(const DbStateData* data) : NetPacketBase(data, 0x1c) {
}

CPacketDbState::~CPacketDbState() {
}

CPacketDbState* CPacketDbState::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketDbState(data, size);
}

int CPacketDbState::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const DbStateData* data = static_cast<const DbStateData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_ball08 >= 7) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[0])) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[1])) {
        return 0;
    }
    if (!IsFinite(data->m_position0c[2])) {
        return 0;
    }
    return 1;
}

int IsFinite(float value) {
    if (IsNan(value)) {
        return 0;
    }
    if (IsInfinite(value)) {
        return 0;
    }
    return 1;
}


}  // namespace Battle
}  // namespace Game
}  // namespace XG
