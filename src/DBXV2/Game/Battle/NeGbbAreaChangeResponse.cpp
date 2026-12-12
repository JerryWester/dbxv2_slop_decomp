#include "Game/Battle/NeGbbAreaChangeResponse.h"

namespace XG {
namespace Game {
namespace Battle {

NeGbbAreaChangeResponse::NeGbbAreaChangeResponse() {
    vf01();
}

int NeGbbAreaChangeResponse::GetPacketType() {
    return 0x73;
}

// Stores the host's answer for the player.
int NeGbbAreaChangeResponse::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const GbbAreaChangeResponseData* data =
            static_cast<const GbbAreaChangeResponseData*>(packet->GetData());
        if (data != nullptr) {
            GbbAreaChangeBattleSystem* system = g_1415681c0;
            if (system->IsGbb()) {
                system->m_handlerd5e0.SetResult(data->m_player08, data->m_approved0a != 0);
            }
            return 1;
        }
    }
    return 0;
}

// Sends the evaluation result (1: approved) to the requesting player.
void NeGbbAreaChangeResponse::Request(int player, int result) {
    GbbAreaChangeResponseData data;
    data.m_head.SetSession(g_14157f0b0->m_session50);
    data.m_head.m_sequence04 = NextSequence();
    data.m_player08 = static_cast<short>(player);
    data.m_approved0a = result == 1;
    CPacketGbbAreaChangeResponse packet(&data);
    g_14157f0b0->SendTo(&packet, player, 1);
}

CPacketGbbAreaChangeResponse::CPacketGbbAreaChangeResponse(const GbbAreaChangeResponseData* data)
    : NetPacketBase(data, sizeof(GbbAreaChangeResponseData)) {
}

// Out of line: Request calls 0x1402141a0. PARTIAL: the retail deleting
// destructor 0x1402141b0 inlines it (see CPacketAreaLock).
CPacketGbbAreaChangeResponse::~CPacketGbbAreaChangeResponse() {
}

CPacketGbbAreaChangeResponse* CPacketGbbAreaChangeResponse::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbAreaChangeResponse(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
