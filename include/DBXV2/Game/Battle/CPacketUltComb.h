#pragma once
#include <cstring>
#include "XG/Heap.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payloads and packets of the ultimate combination events (NeUltCombStandby,
// NeUltCombStandbyResult, NeUltCombJoin, NeUltCombResult). The "Req" packets go
// to the host, which answers with the "Ntc" packets. GUESS: field names.

// Payload of packet type 0x18, 0x0c bytes.
struct UltCombStandbyReqData {
    UltCombStandbyReqData() {
        m_head.m_unknown03 = 0;
        m_head.m_type00 = 0x18;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_sequence04 = 0;
        m_value08 = 0.0f;
    }

    NetPacketHead m_head;
    float m_value08;  // 0..300
};
static_assert(sizeof(UltCombStandbyReqData) == 0x0c, "observed payload size");

// Payload of packet type 0x19, 0x0c bytes.
struct UltCombStandbyNtcData {
    // Not a constructor: retail's sender has a /GS cookie for this struct.
    void Reset() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x19;
        m_head.m_session02 = -1;
        m_player08 = -1;
    }

    NetPacketHead m_head;
    signed char m_player08;  // battle slot that may go ahead, -1 when refused
};
static_assert(sizeof(UltCombStandbyNtcData) == 0x0c, "observed payload size");

// Payload of packet type 0x1a, 0x10 bytes: a player's answer to a standby.
struct UltCombJoinReqData {
    UltCombJoinReqData() {
        m_head.m_unknown03 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x1a;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_join08;  // 0 or 1
    float m_value0c;         // 0..300, added up by the host
};
static_assert(sizeof(UltCombJoinReqData) == 0x10, "observed payload size");

// Payload of packet type 0x1b, 0x0c bytes.
struct UltCombJoinNtcData {
    UltCombJoinNtcData() {
        m_head.m_unknown03 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x1b;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    int m_players08;  // bit per battle slot that joined
};
static_assert(sizeof(UltCombJoinNtcData) == 0x0c, "observed payload size");

// Payload of packet type 0x1c, only the head.
struct UltCombStandbyResultReqData {
    UltCombStandbyResultReqData() {
        m_head.m_unknown03 = 0;
        m_head.m_type00 = 0x1c;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_sequence04 = 0;
    }

    NetPacketHead m_head;
};
static_assert(sizeof(UltCombStandbyResultReqData) == 0x08, "observed payload size");

// Payload of packet type 0x1d, 0x10 bytes.
struct UltCombStandbyResultNtcData {
    // Not a constructor: retail's sender has a /GS cookie for this struct.
    void Reset() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x1d;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_result08;   // 0 or 1
    unsigned char m_unknown09;
    unsigned char m_unknown0a;
    unsigned char m_kind0b;     // 0..4
    float m_value0c;            // 0..900
};
static_assert(sizeof(UltCombStandbyResultNtcData) == 0x10, "observed payload size");

// Payload of packet type 0x1e, 0x0c bytes: a player's result.
struct UltCombResultReqData {
    UltCombResultReqData() {
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x1e;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_result08;   // 0 or 1
    unsigned char m_unknown09;  // 1..3
};
static_assert(sizeof(UltCombResultReqData) == 0x0c, "observed payload size");

// Payload of packet type 0x1f, 0x18 bytes.
struct UltCombResultNtcData {
    UltCombResultNtcData() {
        m_head.m_unknown03 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x1f;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;
    unsigned char m_result08;       // 0 or 1
    unsigned char m_players09[14];  // 0..3 per battle slot
};
static_assert(sizeof(UltCombResultNtcData) == 0x18, "observed payload size");

// CPacketUltCombStandbyReq : NetPacketBase (vtable dat_140f94338, type 0x18).
class CPacketUltCombStandbyReq : public NetPacketBase {
public:
    CPacketUltCombStandbyReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketUltCombStandbyReq(const UltCombStandbyReqData* data);
    ~CPacketUltCombStandbyReq() override;
    int vf01() override;  // 0x14022afe0
    static CPacketUltCombStandbyReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const UltCombStandbyReqData* GetBody(NetPacketBase* packet);
};

// CPacketUltCombStandbyNtc : NetPacketBase (vtable dat_140f94370, type 0x19).
class CPacketUltCombStandbyNtc : public NetPacketBase {
public:
    CPacketUltCombStandbyNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketUltCombStandbyNtc(const UltCombStandbyNtcData* data);
    ~CPacketUltCombStandbyNtc() override;
    int vf01() override;  // 0x14022af70
    static CPacketUltCombStandbyNtc* Create(const void* data, int size);
};

// CPacketUltCombJoinReq : NetPacketBase (vtable dat_140f943a8, type 0x1a).
class CPacketUltCombJoinReq : public NetPacketBase {
public:
    CPacketUltCombJoinReq(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketUltCombJoinReq() override;
    int vf01() override;  // 0x14022ae00
    static CPacketUltCombJoinReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const UltCombJoinReqData* GetBody(NetPacketBase* packet);
};

// CPacketUltCombJoinNtc : NetPacketBase (vtable dat_140f943e0, type 0x1b).
class CPacketUltCombJoinNtc : public NetPacketBase {
public:
    CPacketUltCombJoinNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketUltCombJoinNtc(const UltCombJoinNtcData* data);
    ~CPacketUltCombJoinNtc() override;
    int vf01() override;  // 0x14022ad90
    static CPacketUltCombJoinNtc* Create(const void* data, int size);
};

// CPacketUltCombStandbyResultReq : NetPacketBase (vtable dat_140f94418, type 0x1c).
class CPacketUltCombStandbyResultReq : public NetPacketBase {
public:
    CPacketUltCombStandbyResultReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketUltCombStandbyResultReq(const UltCombStandbyResultReqData* data);
    ~CPacketUltCombStandbyResultReq() override;
    static CPacketUltCombStandbyResultReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const UltCombStandbyResultReqData* GetBody(NetPacketBase* packet);
};

// CPacketUltCombStandbyResultNtc : NetPacketBase (vtable dat_140f94450, type 0x1d).
class CPacketUltCombStandbyResultNtc : public NetPacketBase {
public:
    CPacketUltCombStandbyResultNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketUltCombStandbyResultNtc(const UltCombStandbyResultNtcData* data);
    ~CPacketUltCombStandbyResultNtc() override;
    int vf01() override;  // 0x14022b050
    static CPacketUltCombStandbyResultNtc* Create(const void* data, int size);
};

// CPacketUltCombResultReq : NetPacketBase (vtable dat_140f94488, type 0x1e).
class CPacketUltCombResultReq : public NetPacketBase {
public:
    CPacketUltCombResultReq(const void* data, int size) : NetPacketBase(data, size) {}
    ~CPacketUltCombResultReq() override;
    int vf01() override;  // 0x14022af00
    static CPacketUltCombResultReq* Create(const void* data, int size);
    // ICF 0x14020ef00 (GUESS: name).
    static const UltCombResultReqData* GetBody(NetPacketBase* packet);
};

// CPacketUltCombResultNtc : NetPacketBase (vtable dat_140f944c0, type 0x1f).
class CPacketUltCombResultNtc : public NetPacketBase {
public:
    CPacketUltCombResultNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketUltCombResultNtc(const UltCombResultNtcData* data);
    ~CPacketUltCombResultNtc() override;
    int vf01() override;  // 0x14022ae80
    static CPacketUltCombResultNtc* Create(const void* data, int size);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
