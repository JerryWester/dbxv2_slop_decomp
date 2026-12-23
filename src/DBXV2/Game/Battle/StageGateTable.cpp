#include "Game/Battle/StageGateTable.h"
#include <cstring>
#include "XG/MapObject.h"

namespace XG {
namespace Game {
namespace Battle {

// The gates of the stages as the game ships them, one table for normal quests
// and one for the mode with its own gates ("GBBGATE_to_...").
extern const StageGate dat_140f73e80[StageGateTable::kStageCount][StageGateTable::kGateCount];
extern const StageGate dat_140f790a0[StageGateTable::kStageCount][StageGateTable::kGateCount];

// GUESS: names. The part of the battle system and of the quest system that
// tells the mode.
struct GateBattleSystem {
    int IsGbbMode();  // 0x140086cb0, not read
};
struct GateQuestSystem {
    int GetKind() { return m_kinda0 >= 0x13 ? 0x12 : m_kinda0; }

    unsigned char m_unknown00[0xa0];
    int m_kinda0;
};
extern GateBattleSystem* g_1415681c0;
extern GateQuestSystem* g_1415681b8;

namespace {

inline const StageGate* GetDefaults(int stage) {
    if (g_1415681c0 != nullptr && g_1415681c0->IsGbbMode() && g_1415681b8 != nullptr && g_1415681b8->GetKind() == 16) {
        return dat_140f790a0[stage];
    }
    return dat_140f73e80[stage];
}

inline const StageGate* GetDefault(int stage, int index) {
    if (g_1415681c0 != nullptr && g_1415681c0->IsGbbMode() && g_1415681b8 != nullptr && g_1415681b8->GetKind() == 16) {
        return &dat_140f790a0[stage][index];
    }
    return &dat_140f73e80[stage][index];
}

}  // namespace

void StageGateTable::Clear() {
    for (int i = 0; i < kStageCount; ++i) {
        for (int j = 0; j < kGateCount; ++j) m_gates0000[i][j].Clear();
    }
}

void StageGateTable::SetDefault() {
    StageGate* gate = m_gates0000[0];
    int* state = m_states5220[0];
    for (int i = 0; i < sizeof(m_gates0000) / sizeof(m_gates0000[0]); ++i) {
        for (int j = 0; j < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++j) {
            const StageGate* source = GetDefault(i, j);
            gate->m_name00 = source->m_name00;
            gate->m_target08 = source->m_target08;
            gate->m_unknown0c = source->m_unknown0c;
            gate->m_unknown10 = source->m_unknown10;
            gate->m_unknown14 = source->m_unknown14;
            gate->m_team18 = source->m_team18;
            ++gate;
            *state++ = kUnused;
        }
    }
}

const StageGate* StageGateTable::GetDefaultGates(int stage) { return GetDefaults(stage); }

int StageGateTable::GetDefaultIndex(int stage, const char* name) {
    const StageGate* gates = GetDefaults(stage);
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_name00 != nullptr && std::strcmp(gates[i].m_name00, name) == 0) return i;
    }
    return -1;
}

const StageGate* StageGateTable::GetDefaultGate(int stage, unsigned int index) {
    if (index >= kGateCount) return nullptr;
    return &GetDefaultGates(stage)[index];
}

StageGate* StageGateTable::FindGate(int stage, int target) {
    if (stage < 0 || stage >= sizeof(m_gates0000) / sizeof(m_gates0000[0])) return nullptr;
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_target08 >= 0 && gates[i].m_target08 == target) {
            return &gates[i];
        }
    }
    return nullptr;
}

StageGate* StageGateTable::FindGateByName(int stage, const char* name) {
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_name00 != nullptr && std::strcmp(gates[i].m_name00, name) == 0) {
            return &gates[i];
        }
    }
    return nullptr;
}

StageGate* StageGateTable::FindGateOfObject(int stage, const MapObject* object) {
    if (object == nullptr) return nullptr;
    return FindGateByName(stage, object->m_name.c_str());
}

StageGate* StageGateTable::GetGate(int stage, unsigned int index) {
    if (index >= kGateCount) return nullptr;
    return &m_gates0000[stage][index];
}

int StageGateTable::GetState(int stage, int target) {
    if (stage < 0 || stage >= sizeof(m_gates0000) / sizeof(m_gates0000[0])) return kUnused;
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_target08 >= 0 && gates[i].m_target08 == target) {
            return m_states5220[stage][i];
        }
    }
    return kUnused;
}

int StageGateTable::GetStateByName(int stage, const char* name) {
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_name00 != nullptr && std::strcmp(gates[i].m_name00, name) == 0) {
            return m_states5220[stage][i];
        }
    }
    return kUnused;
}

int StageGateTable::GetTarget(int stage, int index) {
    if (stage < 0 || stage >= sizeof(m_gates0000) / sizeof(m_gates0000[0])) return -1;
    if (static_cast<unsigned int>(index) >= kGateCount) return -1;
    return m_gates0000[stage][index].m_target08;
}

void StageGateTable::ClearStates() {
    for (int i = 0; i < kStageCount; ++i) {
        for (int j = 0; j < kGateCount; ++j) m_states5220[i][j] = kUnused;
    }
}

void StageGateTable::SetGate(int stage, int index, const char* name, int target, int open) {
    if (stage >= sizeof(m_gates0000) / sizeof(m_gates0000[0]) || stage < 0 || target < 0) return;
    if (index >= sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]) || index < 0 || name == nullptr) return;
    m_gates0000[stage][index].m_name00 = name;
    m_gates0000[stage][index].m_target08 = target;
    m_gates0000[stage][index].m_unknown0c = 0;
    m_gates0000[stage][index].m_unknown10 = 1;
    m_states5220[stage][index] = open ? kOpen : kClosed;
}

int StageGateTable::SetState(int stage, int target, int state) {
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_target08 >= 0 && gates[i].m_target08 == target) {
            m_states5220[stage][i] = state;
            return 1;
        }
    }
    return 0;
}

int StageGateTable::SetStateByName(int stage, const char* name, int state) {
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_name00 != nullptr && std::strcmp(gates[i].m_name00, name) == 0) {
            m_states5220[stage][i] = state;
            return 1;
        }
    }
    return 0;
}

int StageGateTable::SetUnknown10(int stage, int target, int value) {
    StageGate* gates = m_gates0000[stage];
    for (int i = 0; i < sizeof(m_gates0000[0]) / sizeof(m_gates0000[0][0]); ++i) {
        if (gates[i].m_target08 >= 0 && gates[i].m_target08 == target) {
            gates[i].m_unknown10 = value;
            return 1;
        }
    }
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
