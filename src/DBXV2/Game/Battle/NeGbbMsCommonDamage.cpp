#include "Game/Battle/NeGbbMsCommonDamage.h"

namespace XG {
namespace Game {
namespace Battle {

extern GbbMissionBattleSystem* g_1415681c0;

NeGbbMsCommonDamage::NeGbbMsCommonDamage() {
    vf01();
}

int NeGbbMsCommonDamage::GetPacketType() {
    return 0x77;
}

// Only the first entry travels; the others are marked unused.
void NeGbbMsCommonDamage::Unpack(GbbMsDamageSource* source, GbbMsDamageHit* hit,
                                 const GbbMsCommonDamageData* data) {
    if (source == nullptr || hit == nullptr) {
        return;
    }
    source->m_unknown00 = data->m_source10;
    source->m_unknown04 = data->m_source11;
    source->m_unknown08 = data->m_source13;
    source->m_unknown0c = data->m_source14;
    source->m_unknown10 = data->m_source44;
    source->m_damage14 = data->m_damage18;
    hit->m_vector00.x = data->m_vector1c.x;
    hit->m_vector00.y = data->m_vector1c.y;
    hit->m_vector00.z = data->m_vector1c.z;
    hit->m_vector10.x = data->m_vector28.x;
    hit->m_vector10.y = data->m_vector28.y;
    hit->m_vector10.z = data->m_vector28.z;
    hit->m_vector20.x = data->m_vector34.x;
    hit->m_vector20.y = data->m_vector34.y;
    hit->m_vector20.z = data->m_vector34.z;
    hit->m_unknown30 = data->m_hit12;
    hit->m_unknown34 = data->m_flag51 != 0;
    std::memset(&hit->m_part38, 0, sizeof(hit->m_part38));
    hit->m_part38.m_unknown4c = data->m_hit40;
    std::memset(&hit->m_parta8, 0, sizeof(hit->m_parta8));
    hit->m_parta8.m_unknown00 = data->m_hit46;
    hit->m_parta8.m_unknown0c = data->m_hit48;
    hit->m_parta8.m_unknown0e = data->m_hit4a;
    for (int i = 0; i < 3; ++i) {
        if (i == 0) {
            hit->m_parta8.m_entries10[i].m_unknown00 = data->m_entry4c;
            hit->m_parta8.m_entries10[i].m_unknown02 = data->m_entry4e;
            hit->m_parta8.m_entries10[i].m_unknown04 = data->m_entry50;
        } else {
            hit->m_parta8.m_entries10[i].m_unknown00 = -1;
            hit->m_parta8.m_entries10[i].m_unknown02 = -1;
            hit->m_parta8.m_entries10[i].m_unknown04 = -1;
        }
    }
}

// Hands a received hit to the mission object it names.
int NeGbbMsCommonDamage::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const GbbMsCommonDamageData* data =
        static_cast<const GbbMsCommonDamageData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    GbbMissionBattleSystem* system = g_1415681c0;
    if (system == nullptr) {
        return 0;
    }
    GBBMissionCommon* mission = system->m_missionsf2b0.Find(data->m_key08.m_mission01);
    if (mission != nullptr && mission->m_unknown0c == data->m_key08.m_unknown02) {
        GbbMsDamageSource source;
        GbbMsDamageHit hit;
        Unpack(&source, &hit, data);
        mission->vf15(data->m_head.m_session02, data->m_key08.m_command04, &source, &hit);
    }
    return 1;
}

// Sends the applied damage to every session slot; the own slot takes the
// receive path.
void NeGbbMsCommonDamage::Broadcast(const GBBMissionCommon* mission, float damage,
                                    const GbbMsDamageHit* hit) {
    if (!g_1415681c0->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    unsigned int count = NeNetworkManager::GetPlayerCount();
    GbbMsCommonDamageData data;
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_key08.Reset();
    data.m_key08.m_mission01 = mission->m_id10;
    data.m_key08.SetUnknown02(mission->m_unknown0c);
    data.m_key08.m_unknown03 = mission->m_unknown12;
    data.m_key08.m_command04 = 2;
    GbbMsDamageSource source;
    source.m_damage14 = damage;
    Pack(&data, &source, hit);
    CPacketGbbMsCmnDamage packet(&data);
    for (unsigned int target = 0; target < count; ++target) {
        if (session == target) {
            vf06(&packet);
        } else {
            g_14157f0b0->SendTo(&packet, target, 1);
        }
    }
}

// Runs a hit locally when the session and local player slots agree,
// otherwise sends it.
void NeGbbMsCommonDamage::Request(const GBBMissionCommon* mission,
                                  const GbbMsDamageSource* source, const GbbMsDamageHit* hit) {
    if (!g_1415681c0->IsGbb()) {
        return;
    }
    int session = g_14157f0b0->m_session50;
    NeNetworkManager::GetPlayerCount();
    GbbMsCommonDamageData data;
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = NextSequence();
    data.m_key08.Reset();
    data.m_key08.m_mission01 = mission->m_id10;
    data.m_key08.SetUnknown02(mission->m_unknown0c);
    data.m_key08.m_unknown03 = mission->m_unknown12;
    data.m_key08.m_command04 = 1;
    Pack(&data, source, hit);
    CPacketGbbMsCmnDamage packet(&data);
    if (session == g_14157f0b0->GetLocalPlayer()) {
        vf06(&packet);
    } else {
        g_14157f0b0->Send(&packet, 2, 1);
    }
}

CPacketGbbMsCmnDamage::CPacketGbbMsCmnDamage(const GbbMsCommonDamageData* data)
    : NetPacketBase(data, sizeof(GbbMsCommonDamageData)) {
}

// Out of line: the senders call 0x140218850. PARTIAL: the retail deleting
// destructor 0x140218860 inlines it (see CPacketGbbBattleStats).
CPacketGbbMsCmnDamage::~CPacketGbbMsCmnDamage() {
}

CPacketGbbMsCmnDamage* CPacketGbbMsCmnDamage::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketGbbMsCmnDamage(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
