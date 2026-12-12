#include "Game/Battle/NeSystemResultScore.h"
#include <algorithm>
#include <array>

namespace XG {
namespace Game {
namespace Battle {

NeSystemResultScore::NeSystemResultScore() {
    vf01();
}

int NeSystemResultScore::GetPacketType() {
    return 0x14;
}

long long NeSystemResultScore::GetScore(char session) {
    auto it = m_scores48.find(session);
    if (it == m_scores48.end()) {
        return -1;
    }
    return it->second.m_score00;
}

int NeSystemResultScore::GetValue(char session) {
    auto it = m_scores48.find(session);
    if (it == m_scores48.end()) {
        return 0;
    }
    return it->second.m_value08;
}

int NeSystemResultScore::vf06(NetPacketBase* packet) {
    if (packet->GetType() != 0x14) {
        return 0;
    }
    return Store(Receive(packet));
}

int NeSystemResultScore::Store(const SystemResultScoreData* data) {
    int session = data->m_head.m_session02;
    if (g_14157f0b0->IsSessionActive(session)) {
        Score score;
        score.m_score00 = data->m_score08;
        score.m_value08 = data->m_value10;
        m_scores48.insert(std::make_pair(static_cast<char>(session), score));
    }
    return 1;
}

// Sends this machine's score; a guest also stores it right away.
void NeSystemResultScore::Request(int value, long long score) {
    SystemResultScoreData data;
    data.m_head.SetSession(g_14157f0b0->m_session50);
    data.m_head.m_sequence04 = NextSequence();
    data.m_value10 = value;
    data.m_score08 = score;
    if (!g_14157f0b0->IsHost()) {
        Store(&data);
    }
    CPacketSystemResultScore packet(&data);
    g_14157f0b0->Send(&packet, 2, 1);
}

// Guest: repeats its own stored score.
void NeSystemResultScore::Resend() {
    if (g_14157f0b0->IsHost()) {
        return;
    }
    char session = static_cast<char>(g_14157f0b0->m_session50);
    auto it = m_scores48.find(session);
    if (it == m_scores48.end()) {
        return;
    }
    int value = it->second.m_value08;
    long long score = it->second.m_score00;
    SystemResultScoreData data;
    data.m_head.m_session02 = session;
    data.m_head.m_sequence04 = NextSequence();
    data.m_value10 = value;
    data.m_score08 = score;
    if (!g_14157f0b0->IsHost()) {
        Store(&data);
    }
    CPacketSystemResultScore packet(&data);
    g_14157f0b0->Send(&packet, 2, 0);
}

// Compares the stored scores with the active slots.
int NeSystemResultScore::UpdateComplete() {
    std::array<int, 6> active;
    active.fill(0);
    int active_count = 0;
    for (unsigned int i = 0; i < 6; ++i) {
        if (g_14157f0b0->IsSessionActive(i)) {
            active.at(i) = 1;
            ++active_count;
        }
    }
    auto count = std::count_if(m_scores48.begin(), m_scores48.end(),
                               [&active](const std::pair<const char, Score>& entry) {
                                   return active.at(entry.first) != 0;
                               });
    m_complete88 = count == active_count;
    return m_complete88;
}

CPacketSystemResultScore::CPacketSystemResultScore(const SystemResultScoreData* data)
    : NetPacketBase(data, sizeof(SystemResultScoreData)) {
}

CPacketSystemResultScore* CPacketSystemResultScore::Create(const void* data, int size) {
    if (data == nullptr) {
        return nullptr;
    }
    return XG_NEW CPacketSystemResultScore(data, size);
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
