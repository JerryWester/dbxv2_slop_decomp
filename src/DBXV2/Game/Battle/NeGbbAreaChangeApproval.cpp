#include "Game/Battle/NeGbbAreaChangeApproval.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Area change handler at battle system +0xd5e0.
struct GbbAreaChangeHandler {
    // sub_1401a1600
    int Approve(int kind, int player, int area, int unknown0e, int unknown10);
    void SetResult(int player, int result);  // sub_1401a35b0: +0x1c98 table
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbAreaChangeBattleSystem {
    int IsGbb();  // sub_140155f70
    unsigned char m_unknown0000[0xd5e0];
    GbbAreaChangeHandler m_handlerd5e0;  // +0xd5e0
};
extern GbbAreaChangeBattleSystem* g_1415681c0;

// View of the response event singleton (NeGbbAreaChangeResponse).
struct GbbAreaChangeResponder {
    void Request(int player, int result);  // sub_1402140d0
};
extern GbbAreaChangeResponder* g_1415819a0;

NeGbbAreaChangeApproval::NeGbbAreaChangeApproval() {
    vf01();
}

int NeGbbAreaChangeApproval::GetPacketType() {
    return 0x72;
}

// Host side: evaluates the request and answers the requesting player.
int NeGbbAreaChangeApproval::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const GbbAreaChangeApprovalData* data =
            static_cast<const GbbAreaChangeApprovalData*>(packet->GetData());
        if (data != nullptr) {
            GbbAreaChangeBattleSystem* system = g_1415681c0;
            if (system->IsGbb()) {
                int result;
                {
                    MonitorLock lock(m_monitor08);
                    result = system->m_handlerd5e0.Approve(data->m_kind08, data->m_player0a,
                                                           data->m_area0c, data->m_unknown0e,
                                                           data->m_unknown10);
                }
                g_1415819a0->Request(data->m_player0a, result);
            }
            return 1;
        }
    }
    return 0;
}

// Requests an area change. The local player is evaluated directly, any other
// player's request goes to the host. Returns 0 outside the Gbb mode.
int NeGbbAreaChangeApproval::Request(int kind, int player, int area, int unknown0e, int unknown10) {
    GbbAreaChangeBattleSystem* system = g_1415681c0;
    if (!system->IsGbb()) {
        return 0;
    }
    if (g_14157f0b0->GetLocalPlayer() == player) {
        int result;
        {
            MonitorLock lock(m_monitor08);
            result = system->m_handlerd5e0.Approve(kind, player, area, unknown0e, unknown10);
        }
        system->m_handlerd5e0.SetResult(player, result);
    } else {
        GbbAreaChangeApprovalData data;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        data.m_kind08 = static_cast<short>(kind);
        data.m_player0a = static_cast<short>(player);
        data.m_area0c = static_cast<short>(area);
        data.m_unknown0e = static_cast<short>(unknown0e);
        data.m_unknown10 = static_cast<short>(unknown10);
        CPacketGbbAreaChangeApproval packet(&data);
        g_14157f0b0->Send(&packet, 2, 1);
    }
    return 1;
}

CPacketGbbAreaChangeApproval::CPacketGbbAreaChangeApproval(const GbbAreaChangeApprovalData* data)
    : NetPacketBase(data, sizeof(GbbAreaChangeApprovalData)) {
}

// Out of line: Request calls 0x140213e20. PARTIAL: the retail deleting
// destructor 0x140213e30 inlines it (see CPacketAreaLock).
CPacketGbbAreaChangeApproval::~CPacketGbbAreaChangeApproval() {
}

CPacketGbbAreaChangeApproval* CPacketGbbAreaChangeApproval::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbAreaChangeApproval(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
