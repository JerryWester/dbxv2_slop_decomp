#include "Game/Battle/NeBattleShotAttrAttack.h"
#include "Game/Battle/Core/MainSystem.h"
#include <cstddef>

namespace XG { namespace Game { namespace Battle {

// Opaque provider caller ABIs; no original nominal signatures or bodies asserted.
int sub_1400928f0(void* local_context);
Shot::IActor* sub_14025d5f0(Shot::Manager* manager, int kind, int id, Mob* owner, int key);
void sub_140252150(Shot::IActor* actor, int kind, unsigned char value, unsigned short extra);
extern Core::MainSystem* g_1415681c0;
extern Shot::Manager* g_14157f960;
extern NeNetworkManager* g_14157f0b0;

static_assert(sizeof(ShotAttrAttackData) == 0x18, "existing packet payload size");
static_assert(sizeof(QueuedShotAttrAttack) == 0x1c, "queued payload plus send flag");
static_assert(sizeof(NeBattleShotAttrAttack) == 0x58, "factory allocation");
static_assert(offsetof(ShotAttrAttackData, m_player14) == 0x14, "wire player slot");
static_assert(offsetof(Core::MainSystem, m_stage6f20) == 0x6f20, "mode comparison field");

NeBattleShotAttrAttack::NeBattleShotAttrAttack() {
    m_pending48.clear();
    vf01();
}

int NeBattleShotAttrAttack::GetPacketType() { return 0x32; }

inline int NeBattleShotAttrAttack::ShouldSuppress(const void*) {
    Core::MainSystem* system = g_1415681c0;
    if (system) {
        if (system->Func155E40() || system->Func156120(0)) return 1;
        Core::MainSystemSub58* context = &system->m_sub58;
        if (context && context->Func0431E0() != -1) return 1;
    }
    return 0;
}

int NeBattleShotAttrAttack::vf06(NetPacketBase* packet) {
    if (packet->GetType() != 0x32) return 0;
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const ShotAttrAttackData* data = static_cast<const ShotAttrAttackData*>(packet->GetData());
    if (!data) return 0;
    Core::MainSystem* system = g_1415681c0;
    if (!system) return 0;
    Shot::Manager* manager = g_14157f960;
    if (!manager) return 0;
    const int kind = data->m_kind08;
    const int id = data->m_kind0a;
    const int match = data->m_kind0c;
    const int stage = data->m_stage0e;
    const int key = data->m_key10;
    const unsigned char player = data->m_player14;
    const unsigned char value = data->m_value15;
    const unsigned short extra = data->m_extra16;
    if (ShouldSuppress(data)) return 0;
    Mob* owner = system->GetPlayer(player);
    if (!owner) return 0;
    if (system->IsGbbMode() && system->m_stage6f20 != stage) return 0;
    Shot::IActor* actor = sub_14025d5f0(manager, kind, id, owner, key);
    if (!actor) return 0;
    if (actor->vf32() == match) sub_140252150(actor, match, value, extra);
    return 1;
}

void NeBattleShotAttrAttack::Queue(int player, Shot::IActor* actor, unsigned char value,
                                  unsigned short extra, int flag) {
    if (player <= -1) return;
    Core::MainSystem* system = g_1415681c0;
    if (!system || !actor || sub_1400928f0(system->GetLocalContext7C()) || system->Func156360()) {
        return;
    }
    QueuedShotAttrAttack entry;
    entry.m_kind08 = static_cast<short>(actor->vf30());
    entry.m_kind0a = static_cast<short>(actor->vf31());
    entry.m_kind0c = static_cast<short>(actor->vf32());
    entry.m_player14 = static_cast<unsigned char>(player);
    entry.m_key10 = actor->vf33();
    entry.m_stage0e = static_cast<short>(system->m_stage6f20);
    entry.m_value15 = value;
    entry.m_extra16 = extra;
    entry.m_flag18 = flag;
    if (ShouldSuppress(&entry)) return;
    MonitorLock lock(m_monitor08);
    auto it = m_pending48.begin();
    while (it != m_pending48.end() && it->m_key10 != entry.m_key10) ++it;
    if (it != m_pending48.end()) m_pending48.erase(it);
    if (static_cast<int>(NeNetworkManager::GetPlayerCount() - 1) < 1) return;
    m_pending48.push_back(entry);
}

void NeBattleShotAttrAttack::vf04(Job::HandlePrefix*) {
    if (!g_14157f960 || !g_1415681c0) return;
    const int sequence = NextSequence();
    for (const QueuedShotAttrAttack& entry : m_pending48) {
        const int flag = entry.m_flag18;
        Core::MainSystem* system = g_1415681c0;
        if (!system) continue;
        const int local = g_14157f0b0->m_session50;
        const unsigned int count = NeNetworkManager::GetPlayerCount();
        ShotAttrAttackData data = {};
        data.m_head.m_type00 = 0x32;
        data.m_head.m_session02 = -1;
        data.m_head.SetSession(g_14157f0b0->m_session50);
        data.m_head.m_sequence04 = sequence;
        data.m_kind08 = entry.m_kind08;
        data.m_kind0a = entry.m_kind0a;
        data.m_kind0c = entry.m_kind0c;
        data.m_key10 = entry.m_key10;
        data.m_player14 = entry.m_player14;
        data.m_stage0e = entry.m_stage0e;
        data.m_value15 = entry.m_value15;
        data.m_extra16 = entry.m_extra16;
        for (unsigned int target = 0; target < count; ++target) {
            if (local == target || !system->Func156210(local, target)) continue;
            CPacketShotAttrAttack packet(&data);
            g_14157f0b0->SendTo(&packet, target, flag);
        }
    }
    m_pending48.clear();
}

}}}
