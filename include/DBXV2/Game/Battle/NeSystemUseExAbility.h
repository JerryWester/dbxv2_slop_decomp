#pragma once
#include <cstddef>
#include <algorithm>
#include <vector>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/NeSystemUseAbility.h"

namespace XG {
namespace Game {
namespace Battle {

// Payload of packet type 0x10, 0x20 bytes: SystemUseAbilityData's words plus
// the three extra arguments of the ability handler. GUESS: field names.
struct SystemUseExAbilityData {
    SystemUseExAbilityData() {
        m_head.m_type00 = 0x10;
        m_head.m_unknown01 = 0;
        // GUESS: form of the clear over head bytes +3..+7 (see
        // GbbSelectableSkillSyncData).
        std::fill_n(reinterpret_cast<unsigned char*>(&m_head) + offsetof(NetPacketHead, m_unknown03),
                    sizeof(NetPacketHead) - offsetof(NetPacketHead, m_unknown03), 0);
        m_head.m_session02 = -1;
    }

    NetPacketHead m_head;  // type 0x10
    int m_ability08;       // packed user, target and kind
    int m_value0c;
    int m_flags10;         // packed
    int m_extra14;
    int m_extra18;
    int m_extra1c;
};
static_assert(sizeof(SystemUseExAbilityData) == 0x20, "observed payload size");

// CPacketSystemUseExAbility : NetPacketBase (vtable dat_140f8b130, type 0x10).
class CPacketSystemUseExAbility : public NetPacketBase {
public:
    CPacketSystemUseExAbility(const void* data, int size) : NetPacketBase(data, size) {}
    explicit CPacketSystemUseExAbility(const SystemUseExAbilityData* data);
    ~CPacketSystemUseExAbility() override;
    static CPacketSystemUseExAbility* Create(const void* data, int size);
};

// NeSystemUseExAbility : INetworkBroadcast : INetworkEvent (vtable
// dat_140f8b058), plus Singleton<NeSystemUseExAbility> at +0x40 (vtable
// dat_140f8b0d0 in the constructor; instance dat_1415683f0). Same as
// NeSystemUseAbility for abilities with extra arguments; both answer with
// the result packet type 0x0f.
class NeSystemUseExAbility : public INetworkBroadcast, public XG::Singleton<NeSystemUseExAbility> {
public:
    NeSystemUseExAbility();
    ~NeSystemUseExAbility() override {}

    void vf01() override;                        // 0x140200590
    void vf04(Job::HandlePrefix* job) override;  // 0x1402007f0
    int vf05(NetPacketBase* packet) override;    // 0x140200520
    int vf06(NetPacketBase* packet) override;    // ICF 0x1401ffa30 (NeSystemUseAbility::vf06)
    int vf07() override;                         // ICF 0x140022a40: request type 0x10
    int GetPacketType() override;                // ICF 0x1401ffa10: 0x0f

    // Queues the use of an ability (GUESS: name).
    void Use(int ability, int value, int flags, int extra0, int extra1, int extra2);  // 0x140200710

private:
    // GUESS: inlined helpers. Each sends its own copy of the payload.
    void SendRequest(const SystemUseExAbilityData& request) {
        SystemUseExAbilityData data = request;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketSystemUseExAbility packet(&data);
        g_14157f0b0->Send(&packet, 4, 1);
    }
    void SendResult(const SystemUseAbilityResultEntry& result) {
        SystemUseAbilityData data = result.m_data04;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        CPacketSystemUseAbilityResult packet(&data);
        g_14157f0b0->SendTo(&packet, result.m_target00, 1);
    }

    std::vector<SystemUseExAbilityData> m_requests48;      // +0x48
    std::vector<SystemUseAbilityResultEntry> m_results60;  // +0x60
};

}  // namespace Battle
}  // namespace Game
}  // namespace XG
