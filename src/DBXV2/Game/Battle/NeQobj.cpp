#include "Game/Battle/NeQobj.h"
#include "XG/Monitor.h"

void sub_140183ff0(const char* format, ...);  // debug print

namespace XG {
namespace Game {
namespace Battle {

// Quest battle system (dat_1415681b8). GUESS: names.
struct QobjCastTable {
    void Func140805650(int npc, int value, int command, int session);
};
struct QobjSystem {
    unsigned char m_unknown000[0x930];
    QobjCastTable* m_casts930;
};
extern QobjSystem* g_1415681b8;

// GUESS: an inlined helper.
inline const char* GetCommandName(int command) {
    const char* name = "";
    switch (command) {
    case QobjData::kSetState:
        name = "SET_STATE";
        break;
    case QobjData::kCheck:
        name = "CHECK";
        break;
    case QobjData::kTalkOk:
        name = "TALK_OK";
        break;
    case QobjData::kTalkNg:
        name = "TALK_NG";
        break;
    case QobjData::kNpcToMob:
        name = "NPC2MOB";
        break;
    }
    return name;
}

NeQobj::NeQobj() {
    vf01();
}

int NeQobj::GetPacketType() {
    return 0x47;
}

// Hands a command to the quest's characters.
int NeQobj::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const QobjData* data = static_cast<const QobjData*>(packet->GetData());
        if (data != nullptr) {
            QobjCastTable* casts = g_1415681b8->m_casts930;
            if (casts != nullptr) {
                switch (data->m_kind08) {
                case 1:
                    casts->Func140805650(data->m_npc09, data->m_value0a, data->m_command0b,
                                         data->m_head.m_session02);
                    break;
                }
            }
            return 1;
        }
    }
    return 0;
}

void NeQobj::Request(int kind, int npc, int value, int command) {
    QobjData data;
    data.m_kind08 = kind;
    data.m_npc09 = npc;
    data.m_value0a = value;
    data.m_command0b = command;
    Queue(-1, data);
}

void NeQobj::Queue(int target, const QobjData& data) {
    MonitorLock lock(m_monitor08);
    if (g_14157f0b0->IsConnected()) {
        Entry entry;
        entry.m_target00 = target;
        entry.m_data04 = data;
        m_queue48.push_back(entry);
        const char* name = GetCommandName(data.m_command0b);
        int session = g_14157f0b0->m_session50;
        sub_140183ff0("-%d-Npc talk Send [%s][%d]", session, name, data.m_head.m_sequence04);
    }
}

void NeQobj::RequestTo(int session, int kind, int npc, int value, int command) {
    QobjData data;
    data.m_kind08 = kind;
    data.m_npc09 = npc;
    data.m_value0a = value;
    data.m_command0b = command;
    Queue(session, data);
}

// Sends every queued command, then empties the queue.
void NeQobj::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        const Entry& entry = m_queue48[i];
        if (entry.m_target00 == -1) {
            SendToAll(entry.m_data04);
        } else {
            SendToOne(entry.m_target00, entry.m_data04);
        }
    }
    m_queue48.clear();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
