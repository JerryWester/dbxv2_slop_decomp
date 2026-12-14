#include "Game/Battle/CPacketAIParentConfirm.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Battle {

CPacketAIParentConfirmCheckNtc::CPacketAIParentConfirmCheckNtc(const AIParentConfirmCheckNtcData* data) : NetPacketBase(data, 0x10) {
}

CPacketAIParentConfirmCheckNtc::~CPacketAIParentConfirmCheckNtc() {
}

CPacketAIParentConfirmCheckNtc* CPacketAIParentConfirmCheckNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAIParentConfirmCheckNtc(data, size);
}

CPacketAIParentConfirmCheckReq::CPacketAIParentConfirmCheckReq(const AIParentConfirmCheckReqData* data) : NetPacketBase(data, 0xc) {
}

CPacketAIParentConfirmCheckReq::~CPacketAIParentConfirmCheckReq() {
}

CPacketAIParentConfirmCheckReq* CPacketAIParentConfirmCheckReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAIParentConfirmCheckReq(data, size);
}

CPacketAIParentConfirmReplyNtc::~CPacketAIParentConfirmReplyNtc() {
}

CPacketAIParentConfirmReplyNtc* CPacketAIParentConfirmReplyNtc::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAIParentConfirmReplyNtc(data, size);
}

CPacketAIParentConfirmReplyReq::CPacketAIParentConfirmReplyReq(const AIParentConfirmReplyReqData* data) : NetPacketBase(data, 0x10) {
}

CPacketAIParentConfirmReplyReq::~CPacketAIParentConfirmReplyReq() {
}

CPacketAIParentConfirmReplyReq* CPacketAIParentConfirmReplyReq::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketAIParentConfirmReplyReq(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
