#include "Game/Battle/NeSystemOverlimit.h"

int xv2p_ProtectIsGbbMode();

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct NeBattlePlayer {
    int IsOverlimitBlocked();  // sub_1400d02d0

    unsigned char m_unknown0000[0x44];
    unsigned int m_index44;
    unsigned char m_unknown0048[0x2300 - 0x48];
    int m_event_id2300;  // passed to QmlIdToEventCast
};

// GUESS: names. GBB event cast of a battle player.
struct OverlimitEventCast {
    unsigned char Func7DE420();  // sub_1407de420
};
OverlimitEventCast* QmlIdToEventCast(int id);

// GUESS: name. The player's GBB event cast value, 0 outside GBB.
inline unsigned char GetEventCast(const NeBattlePlayer* player) {
    OverlimitEventCast* event_cast =
        xv2p_ProtectIsGbbMode() ? QmlIdToEventCast(player->m_event_id2300) : nullptr;
    return event_cast != nullptr ? event_cast->Func7DE420() : 0;
}

// GUESS: names. Per-team overlimit state of the battle system (+0x4ef0);
// teams are 1 and 2.
struct OverlimitState {
    void Reset();                         // sub_14016e320
    int IsUsed(int team);                 // sub_14016e6c0
    // Retail checks the team range again before the call.
    bool IsTeamUsed(int team) { return (team == 1 || team == 2) && IsUsed(team); }
    void Activate(int team);              // sub_14016e6f0
    void SetCast(int cast, int team);     // sub_14016e780
    void SetPlayer(int player, int team); // sub_14016e7b0
};

// GUESS: names. Battle player slot (battle system +0xf8, stride 0x1f0).
struct OverlimitSlot {
    int m_team00;
    unsigned char m_unknown004[0x1ec];
};

// GUESS: names. Battle system (dat_1415681c0).
struct OverlimitBattleSystem {
    NeBattlePlayer* GetPlayer(int index) {
        if (static_cast<unsigned int>(index) >= 14) {
            return nullptr;
        }
        return m_players3a58[index];
    }

    unsigned char m_unknown0000[0xf8];
    OverlimitSlot m_slots00f8[14];
    unsigned char m_unknown1c18[0x3a58 - 0x1c18];
    NeBattlePlayer* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4ef0 - 0x3ac8];
    OverlimitState m_overlimit4ef0;
};
extern OverlimitBattleSystem* g_1415681c0;

CPacketSystemOverlimitEnable::CPacketSystemOverlimitEnable(const SystemOverlimitData* data)
    : NetPacketBase(data, sizeof(SystemOverlimitData)) {
}

CPacketSystemOverlimitEnableRequest::CPacketSystemOverlimitEnableRequest(
    const SystemOverlimitData* data)
    : NetPacketBase(data, sizeof(SystemOverlimitData)) {
}

CPacketSystemOverlimitEnable* CPacketSystemOverlimitEnable::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemOverlimitEnable(data, size);
}

CPacketSystemOverlimitEnableRequest* CPacketSystemOverlimitEnableRequest::Create(
    const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemOverlimitEnableRequest(data, size);
}

inline void NeSystemOverlimit::vf01() {
    INetworkEvent::vf01();
    g_1415681c0->m_overlimit4ef0.Reset();
    m_requests48.reset();
}

NeSystemOverlimit::NeSystemOverlimit() {
    vf01();
}

int NeSystemOverlimit::GetPacketType() {
    return 0x67;
}

// Applies an enable notice (clients) or an accepted request (host).
// Equivalent source: retail keeps the host path's team byte in r8 and is 7
// bytes longer; the register and scheduling difference remains.
int NeSystemOverlimit::vf06(NetPacketBase* packet) {
    if (packet->GetType() != 0x67) {
        return 0;
    }
    switch (packet->GetSubType()) {
    case 0x69: {
        if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            break;
        }
        const SystemOverlimitData* data = static_cast<const SystemOverlimitData*>(packet->GetData());
        if (data == nullptr || (data->m_team09 != 1 && data->m_team09 != 2)) {
            break;
        }
        OverlimitBattleSystem* battle = g_1415681c0;
        if (battle == nullptr) {
            break;
        }
        NeNetworkManager* manager = g_14157f0b0;
        if (manager == nullptr || manager->m_host54 != 0) {
            break;
        }
        OverlimitState* state = &battle->m_overlimit4ef0;
        state->SetPlayer(data->m_player08, data->m_team09);
        if (xv2p_ProtectIsGbbMode()) {
            state->SetCast(data->m_cast0a, data->m_team09);
        }
        state->Activate(data->m_team09);
        break;
    }
    case 0x68: {
        if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
            break;
        }
        const SystemOverlimitData* data = static_cast<const SystemOverlimitData*>(packet->GetData());
        if (data == nullptr || (data->m_team09 != 1 && data->m_team09 != 2)) {
            break;
        }
        OverlimitBattleSystem* battle = g_1415681c0;
        if (battle == nullptr) {
            break;
        }
        NeNetworkManager* manager = g_14157f0b0;
        if (manager == nullptr || manager->m_host54 == 0) {
            break;
        }
        OverlimitState* state = &battle->m_overlimit4ef0;
        if (state->IsTeamUsed(data->m_team09)) {
            break;
        }
        state->SetPlayer(data->m_player08, data->m_team09);
        if (xv2p_ProtectIsGbbMode()) {
            state->SetCast(data->m_cast0a, data->m_team09);
        }
        state->Activate(data->m_team09);

        SystemOverlimitData notice(0x69);
        notice.m_head.SetSession(manager->m_session50);
        notice.m_head.m_sequence04 = NextSequence();
        notice.m_player08 = data->m_player08;
        notice.m_team09 = data->m_team09;
        notice.m_cast0a = data->m_cast0a;
        CPacketSystemOverlimitEnable send(&notice);
        manager->Send(&send, 3, 1);
        break;
    }
    }
    return 1;
}

void NeSystemOverlimit::Request(const NeBattlePlayer* player) {
    if (player != nullptr) {
        m_requests48.set(player->m_index44);
    }
}


// Sends the queued requests to the host. Equivalent source: retail stores
// the zero of the failed GBB cast checks from the tested register (no
// separate zero store); the source forms tried keep a separate store.
void NeSystemOverlimit::vf04(Job::HandlePrefix* job) {
    if (m_requests48.none()) {
        return;
    }
    OverlimitBattleSystem* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    NeNetworkManager* manager = g_14157f0b0;
    if (manager == nullptr) {
        return;
    }
    for (int i = 0; i < 14; ++i) {
        if (!m_requests48.test(i)) {
            continue;
        }
        NeBattlePlayer* player = battle->GetPlayer(i);
        if (player == nullptr || player->IsOverlimitBlocked()) {
            continue;
        }
        SystemOverlimitData data(0x68);
        data.m_head.SetSession(manager->m_session50);
        data.m_head.m_sequence04 = NextSequence();
        data.m_player08 = static_cast<unsigned char>(i);
        data.SetTeam(g_1415681c0->m_slots00f8[i].m_team00);
        data.m_cast0a = GetEventCast(player);
        CPacketSystemOverlimitEnableRequest send(&data);
        manager->Send(&send, 2, 1);
    }
    m_requests48.reset();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
