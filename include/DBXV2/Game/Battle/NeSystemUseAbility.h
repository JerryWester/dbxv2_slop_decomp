#pragma once
#include <cstring>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet types 0x0e (request) and 0x0f (result), 0x14 bytes.
// GUESS: field names. The two packed words are handed to the ability
// handler (sub_140067f30) unchanged.
struct SystemUseAbilityData {
    SystemUseAbilityData() {
        std::memset(this, 0, sizeof(*this));
        m_head.m_type00 = 0x0e;
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x0e or 0x0f
    int m_ability08;       // packed user, target and kind
    int m_value0c;
    int m_flags10;         // packed
};
static_assert(sizeof(SystemUseAbilityData) == 0x14, "observed payload size");

// A result and the session slot it is sent to.
struct SystemUseAbilityResultEntry {
    int m_target00;
    SystemUseAbilityData m_data04;
};
static_assert(sizeof(SystemUseAbilityResultEntry) == 0x18, "observed entry size");

// CPacketSystemUseAbility : NetPacketBase (vtable dat_140f8ae70, type 0x0e).
class CPacketSystemUseAbility : public NetPacketBase {
public:
    CPacketSystemUseAbility(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemUseAbility(const SystemUseAbilityData* data);
    ~CPacketSystemUseAbility() override;
    static CPacketSystemUseAbility* Create(const void* data, int size);
};

// CPacketSystemUseAbilityResult : NetPacketBase (vtable dat_140f8aef8, type
// 0x0f). Also sent by NeSystemUseExAbility.
class CPacketSystemUseAbilityResult : public NetPacketBase {
public:
    CPacketSystemUseAbilityResult(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemUseAbilityResult(const SystemUseAbilityData* data);
    ~CPacketSystemUseAbilityResult() override;
    static CPacketSystemUseAbilityResult* Create(const void* data, int size);
};

extern NeNetworkManager* g_14157f0b0;

// NeSystemUseAbility : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8ad98), plus Singleton<NeSystemUseAbility> at +0x40 (vtable
// dat_140f8ae10 in the constructor; instance dat_1415683f8). Shares the use
// of an ability with the other players.
class NeSystemUseAbility : public INetworkBroadcast, public XG::Singleton<NeSystemUseAbility> {
public:
    NeSystemUseAbility();
    ~NeSystemUseAbility() override {}

    void vf01() override;                        // 0x1401ffaf0
    void vf04(Job::HandlePrefix* job) override;  // 0x1401ffd40
    int vf05(NetPacketBase* packet) override;    // 0x1401ffa80
    int vf06(NetPacketBase* packet) override;    // 0x1401ffa30
    int vf07() override;                         // 0x1401ffa20: request type
    int GetPacketType() override;                // 0x1401ffa10

    // Queues the use of an ability (GUESS: name).
    void Use(int ability, int value, int flags);  // 0x1401ffc90

private:
    // GUESS: inlined helpers. Each sends its own copy of the payload.
    void SendRequest(const SystemUseAbilityData& request) {
        SystemUseAbilityData data = request;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketSystemUseAbility packet(&data);
        g_14157f0b0->Send(&packet, 4, 1);
    }
    void SendResult(const SystemUseAbilityResultEntry& result) {
        SystemUseAbilityData data = result.m_data04;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketSystemUseAbilityResult packet(&data);
        g_14157f0b0->SendTo(&packet, result.m_target00, 1);
    }

    // ICF 0x14001f580: empty (GUESS: name).
    static void OnResult(int ability, int value, int session, int flags);

    std::vector<SystemUseAbilityData> m_requests48;        // +0x48
    std::vector<SystemUseAbilityResultEntry> m_results60;  // +0x60
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
