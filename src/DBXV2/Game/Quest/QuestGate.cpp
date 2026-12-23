#include <array>
#include <vector>
#include "Game/Battle/BattleUtil.h"
#include "Game/Battle/HudCockpit.h"
#include "Game/Battle/StageGate.h"
#include "Game/Battle/StageGateTable.h"
#include "Game/Quest/AreaChange.h"
#include "Game/Quest/EventDemo.h"
#include "Game/Quest/QSTResourceManager.h"
#include "Game/Quest/QuestManager.h"

namespace XG {

class MapWorld;
extern std::vector<MapWorld*> g_141587a58;  // the loaded stages

namespace Game {
namespace Quest {

// GUESS: names. The members of the battle and quest systems that the gates need.
struct GateLocal {
    int GetIndex();  // 0x140092050
};
struct GateChara {
    unsigned char m_unknown0000[0x2300];
    int m_cast2300;
};
struct GateNet {
    MapObject* FindPoint(const char* name, Eva::EmVector* pos, Eva::EmVector* dir);  // 0x1401a1dc0
};
struct GateNext {
    unsigned char m_unknown00[0x94];
    int m_stage94;
    int m_target98;
};
struct GateBattle {
    int IsGbb();  // 0x140155f70

    unsigned char m_unknown0000[0x7c];
    GateLocal m_local7c;
    unsigned char m_unknown007d[0x3a58 - 0x7d];
    GateChara* m_players3a58[14];
    unsigned char m_unknown3ac8[0x4a58 - 0x3ac8];
    Battle::HudCockpit* m_hud4a58;
    unsigned char m_unknown4a60[0x4a68 - 0x4a60];
    Battle::StageGateMarks* m_stage4a68;
    unsigned char m_unknown4a70[0x4a80 - 0x4a70];
    GateNext* m_next4a80;
    unsigned char m_unknown4a88[0x6f20 - 0x4a88];
    int m_stage6f20;
    unsigned char m_unknown6f24[0x6f38 - 0x6f24];
    Battle::StageGateTable m_gates6f38;
    unsigned char m_unknowncba0[0xd5e0 - 0xcba0];
    GateNet m_netd5e0;
};
extern GateBattle* g_1415681c0;

struct GateCast {
    unsigned char m_unknown000[0x2dc];
    int m_team2dc;
};
struct GateMap {
    GateCast* GetCast(int index);  // 0x1407e2e30
    int GetCount();                // 0x1407e2eb0
};
struct GateGambit {
    void Unlock(int goal);  // 0x1407c4b80: QuestGambitCategory::Unlock, a bonus goal of the mission
};
struct GateQuest {
    void* GetData();  // 0x14080dbc0
    GateCast* GetCast(int index) {
        if (m_map960 != nullptr && index >= 0 && index < m_map960->GetCount()) return m_map960->GetCast(index);
        return nullptr;
    }
    void UnlockGoal(int goal) {
        if (m_kinda0 == 0x10 && m_gambit9f0 != nullptr) m_gambit9f0->Unlock(goal);
    }

    unsigned char m_unknown000[0xa0];
    int m_kinda0;
    unsigned char m_unknown0a4[0x458 - 0xa4];
    std::array<int, 3> m_stages458;
    unsigned char m_unknown464[0x908 - 0x464];
    AreaChange* m_area908;
    EventDemo* m_demo910;
    unsigned char m_unknown918[0x960 - 0x918];
    GateMap* m_map960;
    unsigned char m_unknown968[0x9f0 - 0x968];
    GateGambit* m_gambit9f0;
};
extern GateQuest* g_1415681b8;
extern void* g_1415827e8;

int sub_140086cb0();                           // whether the GBB mode is on, not read
int sub_140818df0(int kind);                   // whether the quest is of this kind
const wchar_t* sub_140815b00(int id);          // a message of the quest system

namespace {

inline GateChara* GetPlayer(int index) {
    if (g_1415681c0 != nullptr && static_cast<unsigned int>(index) < 14) return g_1415681c0->m_players3a58[index];
    return nullptr;
}

inline GateChara* GetLocalPlayer() {
    return g_1415681c0 != nullptr ? GetPlayer(g_1415681c0->m_local7c.GetIndex()) : nullptr;
}

}  // namespace

int QuestManager::SetGate(int stage, int target, int open, int demo, int message) {
    if (stage < 0 || stage > 72 || target < 0 || target > 72) return 0;
    GateQuest* quest = g_1415681b8;
    if (quest == nullptr) return 0;
    GateBattle* battle = g_1415681c0;
    if (battle == nullptr) return 0;
    Battle::StageGateMarks* marks = battle->m_stage4a68;
    if (marks == nullptr) return 0;
    GateNext* next = battle->m_next4a80;
    if (next == nullptr) return 0;

    if (demo && battle->m_stage6f20 == stage) {
        next->m_stage94 = stage;
        next->m_target98 = target;
        if (quest->m_demo910 != nullptr) quest->m_demo910->Setup(0, open ? 0x27 : 0x28, stage, -1, 0.0f, nullptr);
        if (quest->m_demo910 != nullptr) quest->m_demo910->Start(0, 1);
    } else {
        marks->SetGate(stage, target, open ? Battle::StageGateTable::kOpen : Battle::StageGateTable::kClosed);
        if (open && sub_140086cb0() && sub_140818df0(0x10)) {
            GateBattle* local = g_1415681c0;
            if (local != nullptr) {
                int index = local->m_local7c.GetIndex();
                if (g_1415681c0 != nullptr && static_cast<unsigned int>(index) < 14) {
                    GateChara* player = g_1415681c0->m_players3a58[index];
                    if (player != nullptr) {
                        GateCast* cast = quest->GetCast(player->m_cast2300);
                        if (cast != nullptr) {
                            int own = quest->m_stages458.at(cast->m_team2dc);
                            if (own == stage || own == target) {
                                quest->UnlockGoal(0);
                            } else {
                                quest->UnlockGoal(3);
                            }
                        }
                    }
                }
            }
        }
    }
    if (open && message) {
        const wchar_t* text = sub_140815b00(2);
        if (battle->m_hud4a58 != nullptr) battle->m_hud4a58->AddMessage(text);
    }
    return 1;
}

const char* GetSpawnName(int stage, int area) {
    GateBattle* battle = g_1415681c0;
    if (g_1415681b8->GetData() != nullptr) {
        Battle::StageGate* gate = battle->m_gates6f38.FindGate(stage, area);
        if (gate != nullptr) return gate->m_name00;
    }
    return "";
}

void* FindMapObject(const char* name, Eva::EmVector* pos, Eva::EmVector* dir) {
    MapObject* object;
    if (QSTResourceManager::GetInstancePtr() != nullptr) {
        QstMapNode* node = QSTResourceManager::GetInstancePtr()->GetLocator(name, nullptr, pos, dir);
        if (node != nullptr) return node;
        object = Battle::BattleUtil::GetStagePoint(name, nullptr, pos, dir);
        if (object != nullptr) return object;
        GateBattle* battle = g_1415681c0;
        if (battle != nullptr && battle->IsGbb()) {
            GateNet* net = &battle->m_netd5e0;
            if (net != nullptr) object = net->FindPoint(name, pos, dir);
        }
    } else {
        object = Battle::BattleUtil::GetStagePoint(name, nullptr, pos, dir);
    }
    if (object == nullptr && g_1415827e8 != nullptr) {
        MapWorld* map = static_cast<int>(g_141587a58.size()) > 0 ? g_141587a58[0] : nullptr;
        if (map != nullptr) return Battle::BattleUtil::GetStagePoint(name, map, pos, dir);
    }
    return object;
}

int IsGateOpen(int from, int to) {
    if (g_1415681b8 != nullptr && g_1415681b8->m_area908 != nullptr && g_1415681b8->m_area908->IsGateOpen(from, to)) return 1;
    return 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
