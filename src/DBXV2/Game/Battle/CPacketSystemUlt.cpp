#include "Game/Battle/CPacketSystemUlt.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketSystemTagNtc::CPacketSystemTagNtc(const SystemTagNtcData* data)
    : NetPacketBase(data, sizeof(SystemTagNtcData)) {
}

CPacketSystemUltNtc::CPacketSystemUltNtc(const SystemUltNtcData* data)
    : NetPacketBase(data, sizeof(SystemUltNtcData)) {
}

CPacketSystemUltReq::CPacketSystemUltReq(const SystemUltReqData* data)
    : NetPacketBase(data, sizeof(SystemUltReqData)) {
}

// External to the events' sends; inlined within this packet TU (#806).
CPacketSystemReplyTagReq::~CPacketSystemReplyTagReq() {
}

CPacketSystemTagNtc::~CPacketSystemTagNtc() {
}

CPacketSystemUltNtc::~CPacketSystemUltNtc() {
}

CPacketSystemUltReq::~CPacketSystemUltReq() {
}

CPacketSystemReplyTagReq* CPacketSystemReplyTagReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemReplyTagReq(data, size);
}

CPacketSystemTagNtc* CPacketSystemTagNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemTagNtc(data, size);
}

CPacketSystemUltNtc* CPacketSystemUltNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemUltNtc(data, size);
}

CPacketSystemUltReq* CPacketSystemUltReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemUltReq(data, size);
}

// GUESS: an inlined helper: the payload head agrees with the packet's types.
inline int IsHeadValid(NetPacketBase* packet) {
    unsigned char type = static_cast<const NetPacketHead*>(packet->m_data08)->m_type00;
    if (packet->GetType() != type) {
        return 0;
    }
    unsigned char sub_type = static_cast<const NetPacketHead*>(packet->m_data08)->m_unknown01;
    if (packet->GetSubType() != sub_type) {
        return 0;
    }
    return 1;
}

int CPacketSystemReplyTagReq::vf01() {
    const SystemReplyTagReqData* data = static_cast<const SystemReplyTagReqData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (!IsHeadValid(this)) {
        return 0;
    }
    if (data->m_reply08 > 1) {
        return 0;
    }
    return 1;
}

int CPacketSystemTagNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const SystemTagNtcData* data = static_cast<const SystemTagNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_players08 != 0 && (data->m_players08 & ~0x3f) != 0) {
        return 0;
    }
    return 1;
}

int CPacketSystemUltNtc::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const SystemUltNtcData* data = static_cast<const SystemUltNtcData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if (data->m_player08 >= 14) {
        return 0;
    }
    // The player does not join the own attack.
    if (data->m_players09 != 0) {
        if ((data->m_players09 & (1 << data->m_player08)) != 0) {
            return 0;
        }
        if ((data->m_players09 & ~0x3f) != 0) {
            return 0;
        }
    }
    return 1;
}

int CPacketSystemUltReq::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const SystemUltReqData* data = static_cast<const SystemUltReqData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    if ((data->m_flags08 & ~1) != 0) {
        return 0;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
