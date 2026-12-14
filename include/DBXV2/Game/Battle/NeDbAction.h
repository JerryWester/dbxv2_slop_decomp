#pragma once
#include <vector>
#include "Game/Battle/CPacketDbAction.h"
#include "XG/Singleton.h"
#include "XG/Heap.h"

namespace XG { namespace Game { namespace Battle {

// RTTI: NeDbAction : INetworkEvent, Singleton at +0x40. Factory size 0x78.
class NeDbAction : public INetworkEvent, public XG::Singleton<NeDbAction> {
public:
    NeDbAction();
    ~NeDbAction() override {}
    void vf01() override {
        INetworkEvent::vf01();
        std::vector<DbActionReqData> requests;
        m_requests48.swap(requests);
        std::vector<DbActionNtcData> notices;
        m_notices60.swap(notices);
    }
    void vf04(Job::HandlePrefix* job) override;
    int vf05(NetPacketBase* packet) override;
    int vf06(NetPacketBase* packet) override;
    int vf07() override;
    int GetPacketType() override;
    int vf09() override;  // external folded zero-return
    int vf10() override;  // external folded one-return

    // Descriptive name; operation/player/kind are truncated when queued.
    void Queue(int action, unsigned int player, int kind,
               float x, float y, float z, int extra);

private:
    std::vector<DbActionReqData> m_requests48;
    std::vector<DbActionNtcData> m_notices60;
};

}}}
