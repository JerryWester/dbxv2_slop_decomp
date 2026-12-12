#include "Game/Battle/NeGbbCauseDamageStats.h"
#include "Game/Common/FrameTiming.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Battle player (battle system +0x3a58 table; see Mob).
struct GbbDamagePlayer {
    int GetBattleMode();             // sub_1400c9340
    int IsActive();                  // sub_1400d0210: battle mode 0 or 1
    void AddCausedDamage(float damage);  // sub_1400c0c30: sums into +0x3e0
};

// GUESS: names. Member at battle system +0x58.
struct GbbDamageBattleState {
    int GetResult() const;  // ICF 0x1400431e0: +0x14
};

// GUESS: names. Battle system (dat_1415681c0).
struct GbbDamageBattleSystem {
    int IsGbb();  // sub_140155f70
    GbbDamagePlayer* GetPlayer(int index) {
        if (static_cast<unsigned int>(index) >= 14) {
            return nullptr;
        }
        return m_players3a58[index];
    }
    GbbDamageBattleState* GetState() { return &m_state58; }

    unsigned char m_unknown0000[0x58];
    GbbDamageBattleState m_state58;  // +0x58
    unsigned char m_unknown0059[0x3a58 - 0x59];
    GbbDamagePlayer* m_players3a58[14];  // +0x3a58
};
extern GbbDamageBattleSystem* g_1415681c0;

extern float g_141489c48;  // 0.5: seconds a sum is held before it is sent

NeGbbCauseDamageStats::NeGbbCauseDamageStats() {
    vf01();
}

int NeGbbCauseDamageStats::GetPacketType() {
    return 0x7b;
}

// A received sum always belongs to the local player.
int NeGbbCauseDamageStats::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const GbbCauseDamageStatsData* data =
            static_cast<const GbbCauseDamageStatsData*>(packet->GetData());
        if (data != nullptr && g_1415681c0->IsGbb()) {
            Apply(g_14157f0b0->m_session50, data->m_damage08);
            return 1;
        }
    }
    return 0;
}

// Adds caused damage to a player that fights locally.
void NeGbbCauseDamageStats::Apply(int player, float damage) {
    if (player < 0 || player > 5) {
        return;
    }
    GbbDamageBattleSystem* system = g_1415681c0;
    if (!system->IsGbb()) {
        return;
    }
    MonitorLock lock(m_monitor08);
    GbbDamagePlayer* object = system->GetPlayer(player);
    if (object != nullptr) {
        int mode = object->GetBattleMode();
        if (mode == 0 || mode == 2) {
            object->AddCausedDamage(damage);
        }
    }
}

// Applies local damage directly and sums a remote player's for vf04.
void NeGbbCauseDamageStats::Request(int player, float damage) {
    if (player < 0 || player > 5) {
        return;
    }
    GbbDamageBattleSystem* system = g_1415681c0;
    if (!system->IsGbb()) {
        return;
    }
    GbbDamagePlayer* object = system->GetPlayer(player);
    if (object == nullptr) {
        return;
    }
    int mode = object->GetBattleMode();
    if (mode != 0 && mode != 2) {
        return;
    }
    if (player == g_14157f0b0->m_session50) {
        Apply(g_14157f0b0->m_session50, damage);
    } else if (object->IsActive()) {
        Apply(player, damage);
    } else {
        MonitorLock lock(m_monitor08);
        m_pending48[player].m_damage00 += damage;
        m_pending48[player].m_timer04 = g_141489c48;
    }
}

// Sends each player's sum once its timer ran out or the battle has a result.
void NeGbbCauseDamageStats::vf04(Job::HandlePrefix* job) {
    GbbDamageBattleSystem* system = g_1415681c0;
    if (system == nullptr || !g_14157f0b0->IsConnected() || !system->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    MonitorLock lock(m_monitor08);
    float delta = Common::GetFrameDelta();
    for (int i = 0; i < kPlayerCount; ++i) {
        Pending& pending = m_pending48[i];
        if (pending.m_damage00 <= 0.0f) {
            continue;
        }
        int send = 0;
        GbbDamageBattleState* state = system->GetState();
        if (state != nullptr && state->GetResult() != -1) {
            send = 1;
        }
        pending.m_timer04 -= delta;
        if (!(pending.m_timer04 > 0.0f)) {
            send = 1;
        }
        if (send) {
            GbbCauseDamageStatsData data;
            data.m_head.SetSession(session);
            data.m_head.m_sequence04 = NextSequence();
            data.m_damage08 = pending.m_damage00;
            CPacketGbbCauseDamageStats packet(&data);
            g_14157f0b0->SendTo(&packet, i, 1);
            pending.Clear();
        }
    }
}

CPacketGbbCauseDamageStats::CPacketGbbCauseDamageStats(const GbbCauseDamageStatsData* data)
    : NetPacketBase(data, sizeof(GbbCauseDamageStatsData)) {
}

// Out of line: vf04 calls 0x140214df0. PARTIAL: the retail deleting destructor
// 0x140214e00 inlines it (see CPacketGbbBattleStats).
CPacketGbbCauseDamageStats::~CPacketGbbCauseDamageStats() {
}

CPacketGbbCauseDamageStats* CPacketGbbCauseDamageStats::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbCauseDamageStats(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
