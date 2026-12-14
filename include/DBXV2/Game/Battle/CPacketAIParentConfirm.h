#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Packets of one battle network event. Each wraps a fixed-size payload; the
// constructor from a payload and the destructor are called out of line by the
// event. GUESS: payload type names (their layouts belong to the event).
struct AIParentConfirmCheckNtcData;  // 0x10 bytes

// CPacketAIParentConfirmCheckNtc : NetPacketBase (vtable dat_140f8b7a8).
class CPacketAIParentConfirmCheckNtc : public NetPacketBase {
public:
    CPacketAIParentConfirmCheckNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAIParentConfirmCheckNtc(const AIParentConfirmCheckNtcData* data);
    ~CPacketAIParentConfirmCheckNtc() override;
    static CPacketAIParentConfirmCheckNtc* Create(const void* data, int size);
};

struct AIParentConfirmCheckReqData;  // 0xc bytes

// CPacketAIParentConfirmCheckReq : NetPacketBase (vtable dat_140f8b830).
class CPacketAIParentConfirmCheckReq : public NetPacketBase {
public:
    CPacketAIParentConfirmCheckReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAIParentConfirmCheckReq(const AIParentConfirmCheckReqData* data);
    ~CPacketAIParentConfirmCheckReq() override;
    static CPacketAIParentConfirmCheckReq* Create(const void* data, int size);
};

// CPacketAIParentConfirmReplyNtc : NetPacketBase (vtable dat_140f8b8b8). Only received: no payload
// constructor or out-of-line destructor is emitted.
class CPacketAIParentConfirmReplyNtc : public NetPacketBase {
public:
    CPacketAIParentConfirmReplyNtc(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketAIParentConfirmReplyNtc() override;
    static CPacketAIParentConfirmReplyNtc* Create(const void* data, int size);
};

struct AIParentConfirmReplyReqData;  // 0x10 bytes

// CPacketAIParentConfirmReplyReq : NetPacketBase (vtable dat_140f8b940).
class CPacketAIParentConfirmReplyReq : public NetPacketBase {
public:
    CPacketAIParentConfirmReplyReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketAIParentConfirmReplyReq(const AIParentConfirmReplyReqData* data);
    ~CPacketAIParentConfirmReplyReq() override;
    static CPacketAIParentConfirmReplyReq* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
