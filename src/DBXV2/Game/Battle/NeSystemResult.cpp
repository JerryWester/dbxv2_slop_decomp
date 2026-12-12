#include "Game/Battle/NeSystemResult.h"

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. Object that collects every session slot's battle result.
struct ResultBoard {
    static ResultBoard* Get();  // sub_14023fd50

    unsigned char m_unknown000[0x1d4];
    int m_results1d4[6];    // one per session slot
    float m_values1ec[6];
    int m_evaluates204[6];
};

NeSystemResult::NeSystemResult() {
    vf01();
}

int NeSystemResult::GetPacketType() {
    return 0x13;
}

// Stores the sender's result in its slot.
int NeSystemResult::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemResultData* data = static_cast<const SystemResultData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    ResultBoard* board = ResultBoard::Get();
    board->m_results1d4[data->m_head.m_session02] = data->m_result08;
    board->m_values1ec[data->m_head.m_session02] = data->m_value0c;
    return 1;
}

// Queues this machine's result for every slot.
void NeSystemResult::Request(short result, float value) {
    SystemResultData data;
    data.m_result08 = result;
    data.m_value0c = value;
    Queue(-1, data);
}

// Sends and empties the queue.
void NeSystemResult::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        if (entry.m_target00 == -1) {
            SystemResultData data = entry.m_data04;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemResult packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
        } else {
            SystemResultData data = entry.m_data04;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemResult packet(&data);
            g_14157f0b0->SendTo(&packet, entry.m_target00, 1);
        }
    }
    m_queue48.clear();
}

NeSystemResultEvaluate::NeSystemResultEvaluate() {
    vf01();
}

int NeSystemResultEvaluate::GetPacketType() {
    return 0x15;
}

// Stores the sender's evaluation in its slot.
int NeSystemResultEvaluate::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const SystemResultEvaluateData* data = static_cast<const SystemResultEvaluateData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    ResultBoard* board = ResultBoard::Get();
    board->m_evaluates204[data->m_head.m_session02] = data->m_evaluate0c;
    return 1;
}

// Queues this machine's evaluation for every slot.
void NeSystemResultEvaluate::Request(int evaluate) {
    SystemResultEvaluateData data;
    data.m_evaluate0c = evaluate;
    if (g_14157f0b0->IsConnected()) {
        Entry entry;
        entry.m_target00 = -1;
        entry.m_data04 = data;
        m_queue48.push_back(entry);
    }
}

// Sends and empties the queue.
void NeSystemResultEvaluate::vf04(Job::HandlePrefix* job) {
    for (unsigned int i = 0; i < m_queue48.size(); ++i) {
        Entry entry = m_queue48[i];
        if (entry.m_target00 == -1) {
            SystemResultEvaluateData data = entry.m_data04;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemResultEvaluate packet(&data);
            g_14157f0b0->Send(&packet, 3, 1);
        } else {
            SystemResultEvaluateData data = entry.m_data04;
            data.m_head.SetSession(g_14157f0b0->m_session50);
            data.m_head.m_sequence04 = NextSequence();
            CPacketSystemResultEvaluate packet(&data);
            g_14157f0b0->SendTo(&packet, entry.m_target00, 1);
        }
    }
    m_queue48.clear();
}

CPacketSystemResultEvaluate::CPacketSystemResultEvaluate(const SystemResultEvaluateData* data)
    : NetPacketBase(data, sizeof(SystemResultEvaluateData)) {
}

// Out of line: vf04 calls 0x140223260. PARTIAL: the retail deleting
// destructor 0x140223270 inlines it (see CPacketGbbBattleStats).
CPacketSystemResultEvaluate::~CPacketSystemResultEvaluate() {
}

CPacketSystemResultEvaluate* CPacketSystemResultEvaluate::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResultEvaluate(data, size);
}

CPacketSystemResult::CPacketSystemResult(const SystemResultData* data)
    : NetPacketBase(data, sizeof(SystemResultData)) {
}

// Out of line: vf04 calls 0x140223380. PARTIAL: the retail deleting
// destructor 0x140223390 inlines it (see CPacketGbbBattleStats).
CPacketSystemResult::~CPacketSystemResult() {
}

CPacketSystemResult* CPacketSystemResult::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResult(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
