#pragma once
#include <cstring>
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
    DbStateData() {
        m_head.m_unknown03 = 0;
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x3b;
        m_head.m_session02 = -1;
    }
    NetPacketHead m_head;
    unsigned short m_ball08;    // < 7
    unsigned short m_notify0a;  // 1: NeDbState forwards the position to the quest
    // Separate fields, not an array: a float array gives NeDbState::vf04's
    // local payload a /GS cookie that the retail function lacks.
    float m_x0c;
    float m_y10;
    float m_z14;
    unsigned short m_state18;   // NeDbState: 0 idle, 1 request, 2 accepted, 3 done
    unsigned short m_unknown1a;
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
    // ICF 0x14020ef00 (GUESS: name).
    static const DbStateData* GetBody(NetPacketBase* packet);
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
