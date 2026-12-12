#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payloads and packets of the ultimate attack event (NeSystemUlt) and the
// character change event (NeSystemTag). The "Req" packets go to the host, which
// answers with the "Ntc" packets. GUESS: field names.

// Payload of packet type 9, 0x0c bytes.
struct SystemUltReqData {
    SystemUltReqData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 9;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_flags08;  // bit 0: ask for the other players
    unsigned char m_unknown09;
    unsigned short m_unknown0a;
};
static_assert(sizeof(SystemUltReqData) == 0x0c, "observed payload size");

// Payload of packet type 0x0a, 0x0c bytes.
struct SystemUltNtcData {
    SystemUltNtcData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x0a;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_player08;   // battle slot
    unsigned char m_players09;  // bit per other battle slot, below 0x40
    unsigned short m_unknown0a;
};
static_assert(sizeof(SystemUltNtcData) == 0x0c, "observed payload size");

// Payload of packet type 0x0b, 0x0c bytes.
struct SystemReplyTagReqData {
    SystemReplyTagReqData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x0b;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_reply08;  // 0 or 1
    unsigned char m_unknown09[3];
};
static_assert(sizeof(SystemReplyTagReqData) == 0x0c, "observed payload size");

// Payload of packet type 0x0c, 0x0c bytes.
struct SystemTagNtcData {
    SystemTagNtcData() {
        m_head.m_type00 = 0;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_sequence04 = 0;
        m_head.m_unknown03 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x0c;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_players08;  // bits below 0x40
    // Written out: an array gives retail's /GS cookie in the sender.
    unsigned char m_unknown09[3];
};
static_assert(sizeof(SystemTagNtcData) == 0x0c, "observed payload size");

// CPacketSystemUltReq : NetPacketBase (vtable dat_140f93d18, type 9).
class CPacketSystemUltReq : public NetPacketBase {
public:
    CPacketSystemUltReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemUltReq(const SystemUltReqData* data);
    ~CPacketSystemUltReq() override;
    int vf01() override;  // 0x140228f60
    static CPacketSystemUltReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const SystemUltReqData* GetBody(NetPacketBase* packet);
};

// CPacketSystemUltNtc : NetPacketBase (vtable dat_140f93d50, type 0x0a).
class CPacketSystemUltNtc : public NetPacketBase {
public:
    CPacketSystemUltNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemUltNtc(const SystemUltNtcData* data);
    ~CPacketSystemUltNtc() override;
    int vf01() override;  // 0x140228ed0
    static CPacketSystemUltNtc* Create(const void* data, int size);
};

// CPacketSystemReplyTagReq : NetPacketBase (vtable dat_140f93d88, type 0x0b).
class CPacketSystemReplyTagReq : public NetPacketBase {
public:
    CPacketSystemReplyTagReq(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketSystemReplyTagReq() override;
    int vf01() override;  // 0x140228de0
    static CPacketSystemReplyTagReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const SystemReplyTagReqData* GetBody(NetPacketBase* packet);
};

// CPacketSystemTagNtc : NetPacketBase (vtable dat_140f93dc0, type 0x0c).
class CPacketSystemTagNtc : public NetPacketBase {
public:
    CPacketSystemTagNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemTagNtc(const SystemTagNtcData* data);
    ~CPacketSystemTagNtc() override;
    int vf01() override;  // 0x140228e60
    static CPacketSystemTagNtc* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
