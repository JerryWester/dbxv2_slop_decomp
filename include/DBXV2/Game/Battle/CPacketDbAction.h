#pragma once
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payloads of the DB (dragon ball) action and state sync, 0x1c bytes each.
// GUESS: names; the fields are the ones vf01 validates.
struct DbActionNtcData {
    DbActionNtcData() {
        m_head.m_type00 = 0x3d;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
    }
    NetPacketHead m_head;
    unsigned short m_player08;  // < 14
    unsigned char m_action0a;   // < 7
    unsigned char m_kind0b;     // < 5
    float m_position0c[3];
    int m_extra18;  // observed dword passed through the action service
};
static_assert(sizeof(DbActionNtcData) == 0x1c, "observed payload size");

struct DbActionReqData {
    DbActionReqData() {
        m_head.m_type00 = 0x3c;
        m_head.m_unknown01 = 0;
        m_head.m_session02 = -1;
        m_head.m_unknown03 = 0;
        m_head.m_sequence04 = 0;
    }
    NetPacketHead m_head;
    unsigned short m_player08;
    unsigned char m_action0a;   // < 7
    unsigned char m_kind0b;     // < 5
    float m_position0c[3];
    int m_extra18;  // observed dword passed through the action service
};
static_assert(sizeof(DbActionReqData) == 0x1c, "observed payload size");

struct DbStateData {
    NetPacketHead m_head;
    unsigned short m_ball08;    // < 7
    unsigned char m_unknown0a[2];
    float m_position0c[3];
    unsigned char m_unknown18[4];
};
static_assert(sizeof(DbStateData) == 0x1c, "observed payload size");

// GUESS: name. Not NaN and not infinite (0x14020fdb0; also called by
// CPacketUltComb).
int IsFinite(float value);

// CPacketDbActionNtc : NetPacketBase (vtable dat_140f8dd20).
class CPacketDbActionNtc : public NetPacketBase {
public:
    CPacketDbActionNtc(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketDbActionNtc(const DbActionNtcData* data);  // 0x14020f870
    ~CPacketDbActionNtc() override;                 // 0x14020f900
    int vf01() override;             // 0x14020fbd0
    static CPacketDbActionNtc* Create(const void* data, int size);  // 0x14020fa20
};

// CPacketDbActionReq : NetPacketBase (vtable dat_140f8dce8).
class CPacketDbActionReq : public NetPacketBase {
public:
    CPacketDbActionReq(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketDbActionReq(const DbActionReqData* data);  // 0x14020f8a0
    ~CPacketDbActionReq() override;                 // 0x14020f910
    int vf01() override;             // 0x14020fc70
    static CPacketDbActionReq* Create(const void* data, int size);  // 0x14020fab0
};

// CPacketDbState : NetPacketBase (vtable dat_140f8dcb0).
class CPacketDbState : public NetPacketBase {
public:
    CPacketDbState(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketDbState(const DbStateData* data);  // 0x14020f8d0
    ~CPacketDbState() override;                 // 0x14020f920
    int vf01() override;             // 0x14020fd10
    static CPacketDbState* Create(const void* data, int size);  // 0x14020fb40
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
