// XG::Game::TtlEnergyCharge
#include "XG/Heap.h"
#include "Game/TtlEnergyCharge.h"

namespace XG {
namespace Game {

namespace Common {
float GetFrameDelta();
}

// Percentages of the five kinds of gauges, in the order in which they appear.
extern const int g_ttl_charge_rates[TtlEnergyCharge::kKindCount][TtlEnergyCharge::kIndexCount];  // 0x14112b830

inline int GetTableRate(unsigned int kind, int index) {
    int rate = 0;
    if (kind < TtlEnergyCharge::kKindCount && index >= 0 && index < TtlEnergyCharge::kIndexCount) {
        rate = g_ttl_charge_rates[kind][index];
    }
    return rate;
}

inline int TtlEnergyCharge::Gauge::GetRate(int place) const {
    int index = m_indices[place];
    if (index == -1) return -1;
    return GetTableRate(m_kind, index);
}

TtlEnergyCharge::TtlEnergyCharge() : m_started(0), m_frame_count(0), m_frame(0.0f) {}

int TtlEnergyCharge::GetRate(int team) {
    return m_gauges[team].GetRate(kHitPlace);
}

float TtlEnergyCharge::GetFrame() {
    return m_frame;
}

int TtlEnergyCharge::GetValue(int team, int place) {
    return m_gauges[team].GetRate(place);
}

int TtlEnergyCharge::IsAllStopped() {
    if (m_started) {
        for (const Gauge& gauge : m_gauges) {
            if (gauge.m_moving == 1) return 0;
        }
    }
    return 1;
}

int TtlEnergyCharge::IsStopRequested(int team) {
    if (team < 0 || team >= kTeamCount) return 0;
    if (!m_gauges[team].m_moving) return 0;
    if (IsAllStopped()) return 1;
    if (static_cast<unsigned int>(m_frame) == m_frame_count) return 1;
    if (m_frame >= m_gauges[team].m_stop_frame) return 1;
    return 0;
}

int TtlEnergyCharge::IsStopped(int team) {
    if (static_cast<unsigned int>(team) > kTeamCount - 1) return 1;
    return m_gauges[team].m_moving == 0;
}

// Stops a gauge, with an index at once where that number is in the window.
int TtlEnergyCharge::Stop(int team, int index) {
    if (team < 0 || team >= kTeamCount) return 0;
    if (index >= 0 && index >= kIndexCount) return 0;
    Gauge& gauge = m_gauges[team];
    if (gauge.m_indices[kHitPlace] == -1) return 0;
    if (IsStopped(team)) return 0;
    gauge.m_moving = 0;
    if (index >= 0) {
        for (unsigned int i = 0; i <= m_frame_count / gauge.m_interval; ++i) {
            Step(team, i);
            if (gauge.m_indices[kHitPlace] == index) break;
        }
    }
    return 1;
}

void TtlEnergyCharge::Update() {
    if (IsAllStopped()) return;
    if (static_cast<unsigned int>(m_frame) == m_frame_count) return;
    float delta = Common::GetFrameDelta() * 60.0f;
    for (Gauge& gauge : m_gauges) {
        if (!gauge.m_moving) continue;
        delta = gauge.m_wait < delta ? gauge.m_wait : delta;
        if (gauge.m_wait > 0.0f) {
            gauge.m_wait -= delta;
            if (gauge.m_wait > 0.0f) continue;
        }
        Step(gauge.m_team, static_cast<int>(m_frame) / m_gauges[gauge.m_team].m_interval);
    }
    m_frame += delta;
}

// Moves the numbers on by one place. The last three steps bring no new number,
// and the row stands still once the last one is in the window.
void TtlEnergyCharge::Step(int team, unsigned int step) {
    unsigned int count = m_frame_count / m_gauges[team].m_interval;
    if (m_gauges[team].m_indices[3] == -1 || m_gauges[team].m_indices[2] != -1) {
        m_gauges[team].m_indices[4] = m_gauges[team].m_indices[3];
        m_gauges[team].m_indices[3] = m_gauges[team].m_indices[2];
        m_gauges[team].m_indices[2] = m_gauges[team].m_indices[1];
        m_gauges[team].m_indices[1] = m_gauges[team].m_indices[0];
        if (step >= count - 3) {
            m_gauges[team].m_indices[0] = -1;
        } else {
            unsigned int next = m_gauges[team].m_indices[0] == -1 ? m_gauges[team].m_first : m_gauges[team].m_indices[0] + 1;
            m_gauges[team].m_indices[0] = next % kIndexCount;
        }
    }
    m_gauges[team].m_wait = static_cast<float>(m_gauges[team].m_interval);
}

}  // namespace Game
}  // namespace XG
