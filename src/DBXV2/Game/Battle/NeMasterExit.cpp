#include "Game/Battle/NeMasterExit.h"
#include <cmath>

namespace XG {
namespace Game {
namespace Battle {

// GUESS: names. The battle system's timer and outcome record.
struct BattleTimer {
    int GetScore(int side);                        // sub_14017aab0
    int GetReason();                               // ICF 0x14017aae0
    int GetResult();                               // ICF 0x1400431e0
    void SetTime(float time);                      // sub_14017ab10
    void SetResult(int result);                    // sub_14017ab20
    void SetScore(int side, unsigned char score);  // sub_14017ab50
    void SetReason(int reason);                    // sub_14017ab80
};

// GUESS: names. Battle system (dat_1415681c0).
struct MasterExitBattleSystem {
    void Func140157d50(int value);  // sub_140157d50

    unsigned char m_unknown00[0x58];
    BattleTimer m_timer58;
};
extern MasterExitBattleSystem* g_1415681c0;

// GUESS: an inlined getter; null while there is no battle.
inline BattleTimer* GetBattleTimer() {
    MasterExitBattleSystem* system = g_1415681c0;
    return system ? &system->m_timer58 : nullptr;
}

// Stores the announced outcome in the battle system.
int NeMasterExit::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MasterExitData* data = static_cast<const MasterExitData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    MasterExitBattleSystem* system = g_1415681c0;
    BattleTimer* timer = system ? &system->m_timer58 : nullptr;
    if (timer) {
        int result = 0;
        switch (data->m_result08) {
        case 0:
            result = 1;
            break;
        case 1:
            break;
        default:
            return 0;
        }
        int reason = data->m_reason0a;
        timer->SetResult(result);
        timer->SetReason(reason);
        timer->SetScore(0, data->m_score0c);
        timer->SetScore(1, data->m_score0d);
        system->Func140157d50(data->m_value0e);
    }
    return 1;
}

void NeMasterExit::Notify(int result, int reason, int value, int flag, int host_only, int target) {
    NeNetworkManager* network = g_14157f0b0;
    if (host_only == 1 && !network->IsHost()) {
        return;
    }
    int score0 = 0;
    int score1 = 0;
    MasterExitBattleSystem* system = g_1415681c0;
    if (system) {
        score0 = system->m_timer58.GetScore(0);
        score1 = system->m_timer58.GetScore(1);
    }
    MasterExitData data;
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_result08 = result;
    data.m_reason0a = reason;
    data.m_score0c = score0;
    data.m_score0d = score1;
    data.m_value0e = value;
    CPacketMasterExit packet(&data);
    if (target > -1) {
        network->SendTo(&packet, target, flag);
    } else {
        network->Send(&packet, 8, flag);
    }
}

NeMasterExitCompare::NeMasterExitCompare() {
    vf01();
}

// Checks every connected remote slot; true without a network manager.
int NeMasterExitCompare::IsAllAgreed() {
    NeNetworkManager* network = g_14157f0b0;
    if (network) {
        for (int i = 0; i < 14; ++i) {
            if (NeNetworkManager::Func1401fdb60() && i < NeNetworkManager::Func1401fd8d0() &&
                network->Func1401fdaf0(i) && NeNetworkManager::Func1401fda90(i) &&
                !network->Func1401fd9c0(i) && !m_agreed48[i]) {
                return 0;
            }
        }
    }
    return 1;
}

int NeMasterExitCompare::GetState() {
    return m_state80;
}

int NeMasterExitCompare::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MasterExitCompareData* data = static_cast<const MasterExitCompareData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    return Receive(data);
}

int NeMasterExitCompare::Receive(const MasterExitCompareData* data) {
    if (data == nullptr) {
        return 0;
    }
    BattleTimer* timer = GetBattleTimer();
    switch (data->m_kind0c) {
    case 0: {
        if (timer) {
            int result = 0;
            switch (data->m_result08) {
            case 0:
                result = 1;
                break;
            case 1:
                break;
            default:
                return 0;
            }
            int reason = data->m_reason0a;
            if (timer->GetResult() != result || timer->GetReason() != reason) {
                break;
            }
        }
        SendAgreed(1);
        break;
    }
    case 1:
        SetAgreed(data->m_head.m_session02);
        break;
    case 2:
        m_state80 = 1;
        break;
    }
    return 1;
}

// Answers the host: this machine has the same result.
void NeMasterExitCompare::SendAgreed(int flag) {
    NeNetworkManager* network = g_14157f0b0;
    if (network->IsHost() == 1) {
        return;
    }
    MasterExitCompareData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 2;
    data.m_head.m_session02 = 0;
    data.m_head.SetSession(NeNetworkManager::GetOwnSession());
    data.m_head.m_sequence04 = NextSequence();
    data.m_result08 = 0;
    data.m_reason0a = 0;
    data.m_kind0c = 1;
    CPacketMasterExitCompare packet(&data);
    network->Send(&packet, 6, flag);
}

// Host: sends its own result to compare and counts itself as agreed.
void NeMasterExitCompare::SendCompare(int result, int reason, int flag) {
    NeNetworkManager* network = g_14157f0b0;
    if (!network->IsHost()) {
        return;
    }
    MasterExitCompareData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 2;
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_result08 = result;
    data.m_reason0a = reason;
    data.m_kind0c = 0;
    SetAgreed(data.m_head.m_session02);
    CPacketMasterExitCompare packet(&data);
    network->Send(&packet, 8, flag);
}

// Host: ends the battle without waiting for the missing answers.
void NeMasterExitCompare::SendForce(int flag) {
    NeNetworkManager* network = g_14157f0b0;
    if (!network->IsHost()) {
        return;
    }
    MasterExitCompareData data;
    std::memset(&data, 0, sizeof(data));
    data.m_head.m_type00 = 2;
    data.m_head.m_session02 = 0;
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_result08 = 0;
    data.m_reason0a = 0;
    data.m_kind0c = 2;
    m_state80 = 1;
    CPacketMasterExitCompare packet(&data);
    network->Send(&packet, 8, flag);
}

NeMasterInfo::NeMasterInfo() : m_time48(0.0f), m_sent4c(0) {
    vf01();
}

// Takes over the host's battle time and scores.
int NeMasterInfo::vf06(NetPacketBase* packet) {
    if (!SetReceivedSequence(static_cast<const NetPacketHead*>(packet->m_data08)->m_sequence04)) {
        return 0;
    }
    const MasterInfoData* data = static_cast<const MasterInfoData*>(packet->GetData());
    if (data == nullptr) {
        return 0;
    }
    BattleTimer* timer = GetBattleTimer();
    if (timer) {
        timer->SetTime(data->m_time08);
        timer->SetScore(0, data->m_score0c);
        timer->SetScore(1, data->m_score0d);
    }
    return 1;
}

// Host: sends the time and scores at once when forced, otherwise when a full
// second has passed since the second of the last update.
void NeMasterInfo::Update(float time, int force) {
    NeNetworkManager* network = g_14157f0b0;
    if (!network->IsHost()) {
        return;
    }
    int score0 = 0;
    int score1 = 0;
    MasterExitBattleSystem* system = g_1415681c0;
    if (system) {
        score0 = system->m_timer58.GetScore(0);
        score1 = system->m_timer58.GetScore(1);
    }
    if (m_sent4c == 1) {
        if (!force) {
            float second = m_time48 - std::fmod(m_time48, 1.0f);
            if (!(time - second >= 1.0f)) {
                return;
            }
        }
        m_time48 = time;
    }
    MasterInfoData data;
    data.m_head.SetSession(network->GetLocalPlayer());
    data.m_head.m_sequence04 = NextSequence();
    data.m_time08 = time;
    data.m_score0c = score0;
    data.m_score0d = score1;
    CPacketMasterInfo packet(&data);
    network->Send(&packet, 8, 0);
    m_sent4c = 1;
}

CPacketMasterExit::CPacketMasterExit(const MasterExitData* data)
    : NetPacketBase(data, sizeof(MasterExitData)) {
}

CPacketMasterExitCompare::CPacketMasterExitCompare(const MasterExitCompareData* data)
    : NetPacketBase(data, sizeof(MasterExitCompareData)) {
}

CPacketMasterInfo::CPacketMasterInfo(const MasterInfoData* data)
    : NetPacketBase(data, sizeof(MasterInfoData)) {
}

// The destructors are out of line: the senders call 0x14021ca10, 0x14021ca20
// and 0x14021ca30. PARTIAL: the retail deleting destructors 0x14021ca40,
// 0x14021ca90 and 0x14021cae0 inline them (see CPacketGbbBattleStats).
CPacketMasterExit::~CPacketMasterExit() {
}

CPacketMasterExitCompare::~CPacketMasterExitCompare() {
}

CPacketMasterInfo::~CPacketMasterInfo() {
}

CPacketMasterExit* CPacketMasterExit::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterExit(data, size);
}

CPacketMasterExitCompare* CPacketMasterExitCompare::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterExitCompare(data, size);
}

CPacketMasterInfo* CPacketMasterInfo::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketMasterInfo(data, size);
}

// GUESS: an inlined helper: the payload head agrees with the packet's types.
inline int IsHeadValid(NetPacketBase* packet) {
    int type = static_cast<const NetPacketHead*>(packet->m_data08)->m_type00;
    if (packet->GetType() != type) {
        return 0;
    }
    int sub_type = static_cast<const NetPacketHead*>(packet->m_data08)->m_unknown01;
    if (packet->GetSubType() != sub_type) {
        return 0;
    }
    return 1;
}

// Validates a received payload.
int CPacketMasterExit::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const MasterExitData* data = static_cast<const MasterExitData*>(GetData());
    if (data == nullptr || data->m_result08 >= 2) {
        return 0;
    }
    return 1;
}

// GUESS: inlined float classification helpers. IsNan reads the bits through a
// reference: with a copied value retail's single register load is not
// reproduced.
inline bool IsNan(float value) {
    const unsigned int& bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7f800000) == 0x7f800000 && (bits & 0x7fffff) != 0;
}

inline bool IsInfinite(float value) {
    const unsigned int& bits = *reinterpret_cast<unsigned int*>(&value);
    return (bits & 0x7fffffff) == 0x7f800000;
}

// Validates a received payload: the time must be a number and not negative.
int CPacketMasterInfo::vf01() {
    if (!IsHeadValid(this)) {
        return 0;
    }
    const MasterInfoData* data = static_cast<const MasterInfoData*>(GetData());
    if (data == nullptr) {
        return 0;
    }
    float time = data->m_time08;
    if (IsNan(time) || IsInfinite(time) || !(time >= 0.0f)) {
        return 0;
    }
    return 1;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
