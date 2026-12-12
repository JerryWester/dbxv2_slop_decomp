#include "Game/Battle/NeStageBreak.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketStageBreakNtc::CPacketStageBreakNtc(const StageBreakData* data)
    : NetPacketBase(data, sizeof(StageBreakData)) {
}

CPacketStageBreakReq::CPacketStageBreakReq(const StageBreakData* data)
    : NetPacketBase(data, sizeof(StageBreakData)) {
}

// External to the event's sends; inlined within this packet TU (#806).
CPacketStageBreakNtc::~CPacketStageBreakNtc() {
}

CPacketStageBreakReq::~CPacketStageBreakReq() {
}

CPacketStageBreakNtc* CPacketStageBreakNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketStageBreakNtc(data, size);
}

CPacketStageBreakReq* CPacketStageBreakReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketStageBreakReq(data, size);
}

// Validates a received payload: the type bytes agree and both indices are
// set. CPacketStageBreakReq::vf01 is folded with it.
int CPacketStageBreakNtc::vf01() {
    const StageBreakData* data = static_cast<const StageBreakData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    unsigned char type = static_cast<const NetPacketHead*>(m_data08)->m_type00;
    if (GetType() != type) {
        return 0;
    }
    unsigned char sub_type = static_cast<const NetPacketHead*>(m_data08)->m_unknown01;
    if (GetSubType() != sub_type) {
        return 0;
    }
    if (data->m_body08.m_object00 < 0 || data->m_body08.m_player02 < 0) {
        return 0;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
