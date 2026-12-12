#include "Game/Battle/NeTTLHeartBeat.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketTTLHeartBeatNtc::CPacketTTLHeartBeatNtc(const TTLHeartBeatNtcData* data)
    : NetPacketBase(data, sizeof(TTLHeartBeatNtcData)) {
}

CPacketTTLHeartBeatReq::CPacketTTLHeartBeatReq(const TTLHeartBeatReqData* data)
    : NetPacketBase(data, sizeof(TTLHeartBeatReqData)) {
}

// External to event vf04; inlined within this packet TU (#924).
CPacketTTLHeartBeatNtc::~CPacketTTLHeartBeatNtc() {
}

CPacketTTLHeartBeatReq::~CPacketTTLHeartBeatReq() {
}

CPacketTTLHeartBeatNtc* CPacketTTLHeartBeatNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketTTLHeartBeatNtc(data, size);
}

CPacketTTLHeartBeatReq* CPacketTTLHeartBeatReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketTTLHeartBeatReq(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
