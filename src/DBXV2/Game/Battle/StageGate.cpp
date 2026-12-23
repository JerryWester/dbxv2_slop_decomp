#include "Game/Battle/StageGate.h"
#include <vector>
#include "Game/Battle/StageGateTable.h"
#include "XG/MapWorld.h"

namespace XG {

extern std::vector<MapWorld*> g_141587a58;  // the loaded stages

namespace Game {
namespace Battle {

// GUESS: names. The part of the battle system that keeps the gates.
struct StageGateBattle {
    unsigned char m_unknown0000[0x6f20];
    int m_stage6f20;
    unsigned char m_unknown6f24[0x6f38 - 0x6f24];
    StageGateTable m_gates6f38;
};
extern StageGateBattle* g_1415681c0;

void StageGateMarks::SetGate(int stage, int target, int state) {
    StageGateBattle* battle = g_1415681c0;
    if (battle == nullptr) return;
    StageGate* gate = battle->m_gates6f38.FindGate(stage, target);
    if (gate != nullptr) {
        battle->m_gates6f38.SetState(stage, target, state);
        MapWorld* map = static_cast<int>(g_141587a58.size()) > 0 ? g_141587a58[0] : nullptr;
        if (map != nullptr && stage == battle->m_stage6f20) {
            MapObject* object = map->FindObject(gate->m_name00);
            if (object != nullptr) SetState(object, state);
        }
    }
}

void StageGateMarks::SetState(const MapObject* object, int state) {
    if (object == nullptr) return;
    StageGateMark* mark = FindMark(object);
    if (mark != nullptr) {
        mark->m_state00 = state;
        mark->m_changed08 = 1;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
