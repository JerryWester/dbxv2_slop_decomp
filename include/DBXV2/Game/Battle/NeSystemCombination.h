#pragma once
#include "Game/Battle/INetworkEvent.h"
#include "Game/Battle/CombiCombinationData.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// Combination request/notice event: fourteen pending type-0x60 requests at
// +0x48, answered with type-0x61 CPacketSystemCombinationNtc packets.
class NeSystemCombination : public INetworkEvent,
                            public XG::Singleton<NeSystemCombination> {
public:
    NeSystemCombination();
    ~NeSystemCombination() override {}
    void vf01() override;
    void vf03(const NeBattlePlayer* player) override;
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;
    int vf06(NetPacketBase* packet) override;
    int vf07() override;
    int GetPacketType() override;
    int vf09() override;  // external folded return1 alias
    int vf10() override;  // external folded return0 alias

private:
    CombiCombinationPending m_pending48[14];
};

static_assert(sizeof(NeSystemCombination) == 0x48 + 14 * 0x7c, "pending record range");

}}}
