#include "Game/Battle/CPacketUltComb.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketUltCombStandbyReq::CPacketUltCombStandbyReq(const UltCombStandbyReqData* data)
    : NetPacketBase(data, sizeof(UltCombStandbyReqData)) {
}

CPacketUltCombStandbyNtc::CPacketUltCombStandbyNtc(const UltCombStandbyNtcData* data)
    : NetPacketBase(data, sizeof(UltCombStandbyNtcData)) {
}

CPacketUltCombJoinNtc::CPacketUltCombJoinNtc(const UltCombJoinNtcData* data)
    : NetPacketBase(data, sizeof(UltCombJoinNtcData)) {
}

CPacketUltCombStandbyResultReq::CPacketUltCombStandbyResultReq(const UltCombStandbyResultReqData* data)
    : NetPacketBase(data, sizeof(UltCombStandbyResultReqData)) {
}

CPacketUltCombStandbyResultNtc::CPacketUltCombStandbyResultNtc(const UltCombStandbyResultNtcData* data)
    : NetPacketBase(data, sizeof(UltCombStandbyResultNtcData)) {
}

CPacketUltCombResultNtc::CPacketUltCombResultNtc(const UltCombResultNtcData* data)
    : NetPacketBase(data, sizeof(UltCombResultNtcData)) {
}

// External to the events' sends; inlined within this packet TU (#806).
CPacketUltCombStandbyReq::~CPacketUltCombStandbyReq() {
}

CPacketUltCombStandbyNtc::~CPacketUltCombStandbyNtc() {
}

CPacketUltCombJoinReq::~CPacketUltCombJoinReq() {
}

CPacketUltCombJoinNtc::~CPacketUltCombJoinNtc() {
}

CPacketUltCombStandbyResultReq::~CPacketUltCombStandbyResultReq() {
}

CPacketUltCombStandbyResultNtc::~CPacketUltCombStandbyResultNtc() {
}

CPacketUltCombResultReq::~CPacketUltCombResultReq() {
}

CPacketUltCombResultNtc::~CPacketUltCombResultNtc() {
}

CPacketUltCombStandbyReq* CPacketUltCombStandbyReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombStandbyReq(data, size);
}

CPacketUltCombStandbyNtc* CPacketUltCombStandbyNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombStandbyNtc(data, size);
}

CPacketUltCombJoinReq* CPacketUltCombJoinReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombJoinReq(data, size);
}

CPacketUltCombJoinNtc* CPacketUltCombJoinNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombJoinNtc(data, size);
}

CPacketUltCombStandbyResultReq* CPacketUltCombStandbyResultReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombStandbyResultReq(data, size);
}

CPacketUltCombStandbyResultNtc* CPacketUltCombStandbyResultNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombStandbyResultNtc(data, size);
}

CPacketUltCombResultReq* CPacketUltCombResultReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombResultReq(data, size);
}

CPacketUltCombResultNtc* CPacketUltCombResultNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketUltCombResultNtc(data, size);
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

// GUESS: inlined float classification helpers. IsNan works on a copy of the bits,
// which gives retail's second memory operand (CPacketMasterExit reads them through
// a reference instead).
inline bool IsNan(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0;
}

inline bool IsInfinite(float value) {
    unsigned int bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}

int IsFinite(float value);  // sub_14020fdb0 (GUESS: name)

// GUESS: name. A number from 0 to 300; also used by CPacketUltCombJoinReq.
int IsUltCombValueValid(float value) {
    if (IsNan(value) || IsInfinite(value)) {
        return 0;
    }
    if (value < 0.0f || value > 300.0f) {
        return 0;
    }
    return 1;
}

int CPacketUltCombJoinNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombJoinNtcData* data = static_cast<const UltCombJoinNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_players08 != 0 && (data->m_players08 & ~0x3f) != 0) {
        return 0;
    }
    return 1;
}

int CPacketUltCombJoinReq::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombJoinReqData* data = static_cast<const UltCombJoinReqData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_join08 > 1) {
        return 0;
    }
    if (!IsUltCombValueValid(data->m_value0c)) {
        return 0;
    }
    return 1;
}

int CPacketUltCombResultNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombResultNtcData* data = static_cast<const UltCombResultNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_result08 > 1) {
        return 0;
    }
    for (int i = 0; i < 14; ++i) {
        if (data->m_players09[i] >= 4) {
            return 0;
        }
    }
    return 1;
}

int CPacketUltCombResultReq::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombResultReqData* data = static_cast<const UltCombResultReqData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_result08 > 1) {
        return 0;
    }
    if (data->m_unknown09 < 1 || data->m_unknown09 > 3) {
        return 0;
    }
    return 1;
}

int CPacketUltCombStandbyNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombStandbyNtcData* data = static_cast<const UltCombStandbyNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_player08 < -1 || data->m_player08 >= 14) {
        return 0;
    }
    return 1;
}

int CPacketUltCombStandbyReq::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombStandbyReqData* data = static_cast<const UltCombStandbyReqData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (!IsUltCombValueValid(data->m_value08)) {
        return 0;
    }
    return 1;
}

int CPacketUltCombStandbyResultNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const UltCombStandbyResultNtcData* data = static_cast<const UltCombStandbyResultNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_result08 > 1) {
        return 0;
    }
    if (data->m_unknown0b >= 5) {
        return 0;
    }
    float value = data->m_value0c;
    if (!IsFinite(value)) {
        return 0;
    }
    if (value < 0.0f || value > 900.0f) {
        return 0;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
