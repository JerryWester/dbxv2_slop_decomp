#include "Game/Battle/NeSystemExclusion.h"
#include "Eva/EmRandom.h"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <vector>

namespace XG { namespace Game { namespace Battle {

static_assert(sizeof(NeSystemExclusion::QueuedRequest) == 12, "request payload stride");
static_assert(sizeof(NeSystemExclusion::PendingEntry) == 8, "pending record stride");
static_assert(sizeof(NeSystemExclusion::CallbackEntry) == 16, "callback stride");
static_assert(offsetof(NeSystemExclusion, m_monitor48) == 0x48, "extra monitor");
static_assert(offsetof(NeSystemExclusion, m_requests70) == 0x70, "queued requests");
static_assert(offsetof(NeSystemExclusion, m_pendingB8) == 0xb8, "pending records");
static_assert(offsetof(NeSystemExclusion, m_callbacks100) == 0x100, "callback ring");
static_assert(offsetof(NeSystemExclusion, m_serials148) == 0x148, "peer serials");
static_assert(sizeof(NeSystemExclusion) == 0x180, "observed required prefix");

extern NeNetworkManager* g_14157f0b0;
// Existing shared packet-body provider (also declared by other packet classes).
const void* sub_14020ef00(NetPacketBase* packet);
// Unrecovered game helpers: caller ABI only, without substitute implementations.
void sub_1402126c0(NeSystemExclusion*, const SystemExclusionData* data);
void sub_140212af0(NeSystemExclusion*, int kind, int session);
void ClearPendingFor(NeSystemExclusion*, int kind, int session);
int sub_140212890(NeSystemExclusion*, int kind, std::vector<NeSystemExclusion::QueuedRequest>* group);
int sub_140212a10(NeSystemExclusion*, int kind, int session);
void sub_140212ce0(NeSystemExclusion*, const SystemExclusionData* data, int action);
int sub_140092050(void* selector);
struct AIParentBattleSystem;
extern AIParentBattleSystem* g_1415681c0;

// Reuse the shared opaque player type. Its slot field is observed at +0x44;
// no competing complete player definition is introduced here.
static inline unsigned int PlayerIndex(const NeBattlePlayer* player) {
    unsigned int value;
    std::memcpy(&value, reinterpret_cast<const unsigned char*>(player) + 0x44, sizeof(value));
    return value;
}

NeSystemExclusion::NeSystemExclusion() : m_monitor48(0) {
    vf01();
}

void NeSystemExclusion::vf01() {
    INetworkEvent::vf01();
    m_requests70.Clear();
    m_pendingB8.Clear();
    for (unsigned int i = 0; i < m_callbacks100.GetCount(); ++i) {
        if (m_callbacks100.At(i).m_callback00 != nullptr) {
            delete m_callbacks100.At(i).m_callback00;
            m_callbacks100.At(i).m_callback00 = nullptr;
        }
    }
    m_callbacks100.Clear();
    std::memset(m_serials148, 0, sizeof(m_serials148));
}

int NeSystemExclusion::vf05(NetPacketBase* packet) {
    const QueuedRequest* data = static_cast<const QueuedRequest*>(sub_14020ef00(packet));
    const NetPacketHead* head = static_cast<const NetPacketHead*>(packet->m_data08);
    int session = head->m_session02;
    unsigned int sequence = static_cast<unsigned int>(head->m_sequence04);
    if (m_serials148[session] >= sequence) return 0;
    m_serials148[session] = sequence;
    QueuedRequest notice = *data;
    sub_1402126c0(this, &notice.m_data00);
    return 1;
}

int NeSystemExclusion::vf06(NetPacketBase* packet) {
    if (SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        const SystemExclusionData* data = static_cast<const SystemExclusionData*>(packet->GetData());
        if (data != nullptr) {
            switch (data->m_value0a) {
            case 0: sub_140212af0(this, data->m_value08, data->m_session0b); break;
            case 1: ClearPendingFor(this, data->m_value08, data->m_session0b); break;
            case 2: {
                int session = data->m_session0b;
                int kind = data->m_value08;
                for (unsigned int i = 0; i < m_callbacks100.GetCount(); ++i) {
                    CallbackEntry& entry = m_callbacks100.At(i);
                    if (entry.m_callback00 != nullptr && entry.m_kind08 == kind && entry.m_session0c == session) {
                        entry.m_callback00->Invoke(kind);
                        if (entry.m_callback00 != nullptr) {
                            delete entry.m_callback00;
                            entry.m_callback00 = nullptr;
                        }
                    }
                }
                break;
            }
            default: break;
            }
            return 1;
        }
    }
    return 0;
}

static inline NeSystemExclusion::QueuedRequest MakeQueuedRequest(int session) {
    NeSystemExclusion::QueuedRequest notice;
    notice.m_data00.m_head.SetSession(session);
    return notice;
}

void NeSystemExclusion::vf03(const NeBattlePlayer* player) {
    if (player == nullptr) return;
    m_serials148[PlayerIndex(player)] = 0;
    for (unsigned int i = 0; i < m_requests70.GetCount(); ++i) {
        if (m_requests70.At(i).m_data00.m_head.m_session02 == PlayerIndex(player)) {
            m_requests70.At(i) = QueuedRequest();
        }
    }
    if (g_14157f0b0->IsHost()) {
        for (unsigned int i = 0; i < m_pendingB8.GetCount(); ++i) {
            if (m_pendingB8.At(i).m_kind00 != 0 && m_pendingB8.At(i).m_session04 == PlayerIndex(player)) {
                QueuedRequest notice = MakeQueuedRequest(PlayerIndex(player));
                notice.m_data00.m_value08 = static_cast<unsigned short>(m_pendingB8.At(i).m_kind00);
                notice.m_data00.m_value0a = 0;
                sub_1402126c0(this, &notice.m_data00);
            }
        }
    }
}

static inline SystemExclusionData MakeAnnouncement() {
    SystemExclusionData data;
    data.m_head.m_type00 = 6;
    data.m_session0b = -1;
    return data;
}

// The shared Mob declaration identifies an EmRandom subobject at +0x90.
// Keep the surrounding battle/player layouts opaque and reuse that RNG type.
static inline Eva::EmRandom* PlayerRandom(AIParentBattleSystem* battle, int index) {
    void* player;
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(battle);
    std::memcpy(&player, bytes + 0x3a58 + static_cast<std::ptrdiff_t>(index) * sizeof(void*), sizeof(player));
    if (player == nullptr) return nullptr;
    return reinterpret_cast<Eva::EmRandom*>(static_cast<unsigned char*>(player) + 0x90);
}

struct ExclusionShuffle {
    Eva::EmRandom* m_random;
    unsigned int operator()(unsigned int count) const {
        return static_cast<unsigned int>(m_random->GetFlt() * static_cast<float>(count));
    }
};

void NeSystemExclusion::vf04(Job::HandlePrefix*) {
    AIParentBattleSystem* battle = g_1415681c0;
    if (battle == nullptr) return;
    for (unsigned int i = 0; i < m_requests70.GetCount(); ++i) {
        if (m_requests70.At(i).m_data00.m_head.m_session02 < 0) continue;
        int kind = m_requests70.At(i).m_data00.m_value08;
        std::vector<QueuedRequest> group;
        int ready = sub_140212890(this, kind, &group);
        if (group.empty()) continue;
        bool all = ready > 0;
        for (unsigned int j = 0; j < group.size(); ++j) {
            if (group[j].m_data00.m_value0a == 0) {
                ClearPendingFor(this, kind, group[j].m_data00.m_head.m_session02);
                if (all) group[j] = QueuedRequest();
            }
        }
        if (all) {
            int index = sub_140092050(reinterpret_cast<unsigned char*>(battle) + 0x7c);
            if (static_cast<unsigned int>(index) < 14u) {
                Eva::EmRandom* random = PlayerRandom(battle, index);
                if (random != nullptr) {
                    std::random_shuffle(group.begin(), group.end(), ExclusionShuffle{random});
                }
            }
            for (unsigned int j = 1; j < group.size(); ++j) {
                if (group[j].m_data00.m_head.m_session02 >= 0) {
                    NeNetworkManager* network = g_14157f0b0;
                    SystemExclusionData data = MakeAnnouncement();
                    data.m_head.SetSession(network->GetLocalPlayer());
                    data.m_head.m_sequence04 = NextSequence();
                    data.m_value08 = group[j].m_data00.m_value08;
                    data.m_value0a = 2;
                    data.m_session0b = group[j].m_data00.m_head.m_session02;
                    CPacketSystemExclusionNtc packet(&data);
                    network->SendTo(&packet, data.m_session0b, 1);
                }
            }
            bool pending = false;
            for (unsigned int j = 0; j < m_pendingB8.GetCount(); ++j) {
                if (m_pendingB8.At(j).m_kind00 != 0 &&
                    m_pendingB8.At(j).m_kind00 == static_cast<unsigned int>(kind)) {
                    pending = true;
                    break;
                }
            }
            if (!pending) {
                if (group.front().m_data00.m_head.m_session02 >= 0) {
                    NeNetworkManager* network = g_14157f0b0;
                    SystemExclusionData data = MakeAnnouncement();
                    data.m_head.SetSession(network->GetLocalPlayer());
                    data.m_head.m_sequence04 = NextSequence();
                    data.m_value08 = group.front().m_data00.m_value08;
                    data.m_value0a = 0;
                    data.m_session0b = group.front().m_data00.m_head.m_session02;
                    CPacketSystemExclusionNtc packet(&data);
                    network->Send(&packet, 4, 1);
                }
                sub_140212af0(this, kind, group.front().m_data00.m_head.m_session02);
            } else if (!sub_140212a10(this, kind, group.front().m_data00.m_head.m_session02)) {
                sub_140212ce0(this, &group.front().m_data00, 2);
            }
        } else {
            for (unsigned int j = 0; j < group.size(); ++j) {
                if (group[j].m_data00.m_head.m_session02 >= 0) {
                    NeNetworkManager* network = g_14157f0b0;
                    SystemExclusionData data = MakeAnnouncement();
                    data.m_head.SetSession(network->GetLocalPlayer());
                    data.m_head.m_sequence04 = NextSequence();
                    data.m_value08 = group[j].m_data00.m_value08;
                    data.m_value0a = 1;
                    data.m_session0b = group[j].m_data00.m_head.m_session02;
                    CPacketSystemExclusionNtc packet(&data);
                    network->Send(&packet, 4, 1);
                }
            }
        }
    }
    m_requests70.Clear();
}

// GUESS: name/member boundary. The owned receiver/update use this event helper
// to reset every active pending record with the matching kind and session.
void ClearPendingFor(NeSystemExclusion* event, int kind, int session) {
    for (unsigned int i = 0; i < event->m_pendingB8.GetCount(); ++i) {
        if (event->m_pendingB8.At(i).m_kind00 != 0 &&
            event->m_pendingB8.At(i).m_kind00 == static_cast<unsigned int>(kind) &&
            event->m_pendingB8.At(i).m_session04 == session) {
            event->m_pendingB8.At(i) = NeSystemExclusion::PendingEntry();
        }
    }
}

}}}
