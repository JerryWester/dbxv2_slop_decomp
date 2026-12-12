#include "Game/Battle/NeStageBreak.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Owner of the breakable stage objects (battle system +0x4a68).
struct StageObjectManager {
    int IsBroken(int object, int player, int stage);  // sub_140269b80
    void Break(int object, int player, int stage);    // sub_14026a850
};

// GUESS: names. Record of broken objects per stage (dat_1415822c8).
struct StageBreakRecord {
    int IsBroken(int stage, int object);  // sub_14026f400
    void Add(int stage, int object);      // sub_14026f0d0
};
extern StageBreakRecord* g_1415822c8;

// GUESS: names. Battle system (dat_1415681c0).
struct StageBreakBattleSystem {
    int Func140156360();  // replay or spectator test

    unsigned char m_unknown0000[0x4a68];
    StageObjectManager* m_objects4a68;  // +0x4a68
};
extern StageBreakBattleSystem* g_1415681c0;

NeStageBreak::NeStageBreak() : m_requests60(0) {
    m_queue48.reserve(32);
    vf01();
}

int NeStageBreak::GetPacketType() {
    return 0x21;
}

int NeStageBreak::vf07() {
    return 0x20;
}

// Applies a break announced by the host.
int NeStageBreak::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const StageBreakData* data = static_cast<const StageBreakData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    int object = data->m_body08.m_object00;
    int stage = data->m_body08.m_stage04;
    StageObjectManager* objects = g_1415681c0->m_objects4a68;
    if (objects != nullptr) {
        objects->Break(object, data->m_body08.m_player02, stage);
    }
    StageBreakRecord* record = g_1415822c8;
    if (record != nullptr) {
        record->Add(stage, object);
    }
    return 1;
}

// Host: accepts a reported break unless the object is already broken. The
// host's own reports were applied by the sender and skip that test.
int NeStageBreak::vf05(NetPacketBase* packet) {
    MonitorLock lock(m_monitor08);
    if (packet == nullptr) {
        return 0;
    }
    const StageBreakData* data = CPacketStageBreakReq::GetBody(packet);
    if (data == nullptr) {
        return 0;
    }
    int object = data->m_body08.m_object00;
    int player = data->m_body08.m_player02;
    int stage = data->m_body08.m_stage04;
    int local = g_14157f0b0->GetLocalPlayer();
    int session = static_cast<const NetPacketHead*>(packet->m_data08)->m_session02;
    StageObjectManager* objects = g_1415681c0->m_objects4a68;
    if (objects == nullptr) {
        return 0;
    }
    StageBreakRecord* record = g_1415822c8;
    if (local != session) {
        if (objects->IsBroken(object, player, stage)) {
            return 0;
        }
        if (record != nullptr && record->IsBroken(stage, object)) {
            return 0;
        }
    }
    Entry entry;
    entry.m_object00 = object;
    entry.m_player04 = player;
    entry.m_stage08 = stage;
    m_queue48.push_back(entry);
    objects->Break(object, player, stage);
    if (record != nullptr) {
        record->Add(stage, object);
    }
    return 1;
}

void NeStageBreak::Request(int session, int object, int player, int stage) {
    if (!g_14157f0b0->IsConnected()) {
        return;
    }
    if (g_1415681c0->Func140156360()) {
        return;
    }
    ++m_requests60;
    StageBreakData data(0x20);
    data.m_head.SetSession(session);
    data.m_head.m_sequence04 = m_requests60;
    data.m_body08.m_object00 = object;
    data.m_body08.m_player02 = player;
    data.m_body08.m_stage04 = stage;
    CPacketStageBreakReq packet(&data);
    g_14157f0b0->Send(&packet, 2, 1);
}

// Host: announces the accepted breaks.
void NeStageBreak::vf04(Job::HandlePrefix* job) {
    NeNetworkManager* network = g_14157f0b0;
    int count = static_cast<int>(m_queue48.size());
    for (int i = 0; i < count; ++i) {
        const Entry& entry = m_queue48[i];
        StageBreakData data(0x21);
        data.m_head.SetSession(network->GetLocalPlayer());
        data.m_head.m_sequence04 = NextSequence();
        data.m_body08.m_object00 = entry.m_object00;
        data.m_body08.m_player02 = entry.m_player04;
        data.m_body08.m_stage04 = entry.m_stage08;
        CPacketStageBreakNtc packet(&data);
        network->Send(&packet, 4, 1);
    }
    m_queue48.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
