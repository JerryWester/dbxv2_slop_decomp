#pragma once
#include <bitset>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x67, 0x0c bytes. Subtype 0x68 asks the host to
// enable a player's overlimit (Request), subtype 0x69 is the host's notice.
// GUESS: field names.
struct SystemOverlimitData {
    explicit SystemOverlimitData(unsigned char subtype)
        : m_head(), m_player08(0), m_team09(0), m_cast0a(0), m_unknown0b(0) {
        m_head.m_type00 = 0x67;
        m_head.m_unknown01 = subtype;
        m_head.m_session02 = -1;
    }

    // An int parameter keeps the retail dword load (as SetSession).
    void SetTeam(int team) { m_team09 = static_cast<unsigned char>(team); }

    NetPacketHead m_head;       // type 0x67, subtype 0x68 or 0x69
    unsigned char m_player08;   // battle player slot
    unsigned char m_team09;     // 1 or 2
    unsigned char m_cast0a;     // GBB event cast value (0 outside GBB)
    unsigned char m_unknown0b;
};
static_assert(sizeof(SystemOverlimitData) == 0x0c, "observed payload size");

// CPacketSystemOverlimitEnable : NetPacketBase (vtable dat_140f919d0, 0x69).
class CPacketSystemOverlimitEnable : public NetPacketBase {
public:
    CPacketSystemOverlimitEnable(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemOverlimitEnable(const SystemOverlimitData* data);  // 0x14021f460
    ~CPacketSystemOverlimitEnable() override {}
    static CPacketSystemOverlimitEnable* Create(const void* data, int size);  // 0x14021f4c0
};

// CPacketSystemOverlimitEnableRequest : NetPacketBase (vtable dat_140f91998,
// 0x68).
class CPacketSystemOverlimitEnableRequest : public NetPacketBase {
public:
    CPacketSystemOverlimitEnableRequest(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemOverlimitEnableRequest(const SystemOverlimitData* data);  // 0x14021f490
    ~CPacketSystemOverlimitEnableRequest() override {}
    static CPacketSystemOverlimitEnableRequest* Create(const void* data, int size);  // 0x14021f550
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemOverlimit : INetworkBroadcast : INetworkEvent (vtable
// dat_140f91a18), plus Singleton<NeSystemOverlimit> at +0x40 (vtable
// dat_140f91a90 in the constructor; instance dat_14157fa08). Players ask the
// host to enable their team's overlimit; the host accepts the first player of
// each team and announces it to everyone.
class NeSystemOverlimit : public INetworkBroadcast, public XG::Singleton<NeSystemOverlimit> {
public:
    NeSystemOverlimit();  // 0x14021edd0
    ~NeSystemOverlimit() override {}

    void vf01() override;                        // 0x14021f290
    void vf04(Job::HandlePrefix* job) override;  // 0x14021f2c0
    int vf06(NetPacketBase* packet) override;    // 0x14021eff0
    int GetPacketType() override;                // 0x14021efe0

    // Queues the player's request for the next update (GUESS: name).
    void Request(const NeBattlePlayer* player);  // 0x14021f250

private:
    std::bitset<14> m_requests48;  // +0x48, one bit per battle player slot
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
