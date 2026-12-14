#include "Game/Quest/Attach/AttachAllProducation.h"
#include "Game/Quest/Attach/AttachChara.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. Views of the quest and battle systems.
struct RouteMap {
    int GetCount();                           // sub_1407e2eb0
    Attach::AttachChara* GetCast(int index);  // sub_1407e2e30
};
struct RouteSession {
    int HasFlag(int flag, int value);  // sub_1408066b0
};
struct RouteQuestSystem {
    Attach::AttachChara* FindPlayerCast(int player);  // sub_14006a7a0
    int GetLeaderCode(int side);                      // sub_14080e810
    int GetSubLeaderCode(int side);                   // sub_14080e7e0

    int GetCastCount() {
        if (m_map960 == nullptr) {
            return 0;
        }
        return m_map960->GetCount();
    }
    Attach::AttachChara* GetCast(int index) {
        if (m_map960 == nullptr || index < 0 || index >= m_map960->GetCount()) {
            return nullptr;
        }
        return m_map960->GetCast(index);
    }

    unsigned char m_unknown000[0x440];
    MapGraph* m_graph440;
    unsigned char m_unknown448[0x930 - 0x448];
    RouteSession* m_session930;
    unsigned char m_unknown938[0x960 - 0x938];
    RouteMap* m_map960;
};
extern RouteQuestSystem* g_1415681b8;

struct RouteBattle {
    int GetSide(int team);              // sub_140155020
    int IsVersus();                     // sub_140155f70
    int IsAllied(int team, int other);  // sub_140156480

    unsigned char m_unknown0000[0x6f28];
    int m_loading6f28;
};
extern RouteBattle* g_1415681c0;

int IsRaidBossScaled();          // sub_140818bf0
int IsGateOpen(int from, int to);  // sub_140817950: via AreaChange::IsGateOpen

namespace Attach {

AttachAllProducation::AttachAllProducation() {
    m_conditions60[0] = &AttachAllProducation::CondNone;
    m_conditions60[1] = &AttachAllProducation::CondLost;
    m_conditions60[2] = &AttachAllProducation::CondFixed;
    m_flags44 |= 0x110;
}

inline void AttachAllProducation::ResetState() {
    m_node40 = -1;
    m_player48 = -1;
    m_steps4c = 0;
    m_wait54 = -1.0f;
    m_code58 = -1;
    m_route08.Clear();
    m_flags44 &= ~0x1000u;
}

void AttachAllProducation::vf03() {
    ResetState();
}

inline AttachAllProducation::~AttachAllProducation() {
    ResetState();
    m_route08.Release();
}

void AttachAllProducation::vf01(AttachChara* chara, const AttachParam* param, const AttachOwner* owner) {
    if (param != nullptr && owner != nullptr) {
        m_flags44 |= 1;
        m_condition50 = 0;
    }
}

int AttachAllProducation::IsRouting(AttachChara* chara) {
    if (chara != nullptr && (m_route08.HasSteps() || m_node40 != -1)) {
        return 1;
    }
    return 0;
}

void AttachAllProducation::Route(AttachChara* chara, float delta) {
    if (chara != nullptr) {
        if (!chara->IsEventControlled()) {
            int code = chara->GetCharaCode();
            int node = m_node40;
            if (code != node && !IsGateOpen(code, node)) {
                vf03();
                return;
            }
            if (!(m_flags44 & 0x1000)) {
                RouteQuestSystem* quest = g_1415681b8;
                if (quest != nullptr) {
                    AttachChara* target = quest->FindPlayerCast(m_player48);
                    if (target != nullptr) {
                        int mine = chara->GetCharaCode();
                        if (target->GetCharaCode() == mine) {
                            vf03();
                            return;
                        }
                    }
                }
            }
        }
        if (!(m_flags44 & 0x1000)) {
            m_wait54 -= delta;
            if (m_wait54 >= 0.0f) {
                return;
            }
            m_wait54 = 5.0f;
        }
        if (chara->m_move384 == 2 && m_node40 != -1 && chara->GetCharaCode() != m_node40 && !chara->IsBusy()) {
            chara->MoveTo(m_node40);
        }
        if (chara->GetCharaCode() != m_node40) {
            return;
        }
        if (m_route08.HasSteps()) {
            m_steps4c++;
            m_node40 = m_route08.Pop();
            chara->MoveTo(m_node40);
            return;
        }
    }
    vf03();
}

int AttachAllProducation::StartRoute(AttachChara* chara) {
    if (chara != nullptr) {
        int code = chara->GetCharaCode();
        int target = -1;
        if (!(m_flags44 & 0x1000)) {
            m_player48 = FindTarget(chara, -1);
            RouteQuestSystem* quest = g_1415681b8;
            if (quest != nullptr) {
                AttachChara* cast = quest->FindPlayerCast(m_player48);
                if (cast != nullptr) {
                    target = cast->GetCharaCode();
                }
            }
        } else {
            target = m_code58;
        }
        RouteQuestSystem* quest = g_1415681b8;
        if (quest != nullptr && quest->m_graph440 != nullptr) {
            quest->m_graph440->FindRoute(&m_route08, code, target);
        }
        m_node40 = m_route08.Pop();
    }
    return 0;
}

void AttachAllProducation::vf05(AttachChara* chara, int kind, int value, int extra) {
    switch (static_cast<unsigned int>(kind)) {
    case 0:
        m_flags44 = (m_flags44 & ~0xfu) | (value & 0xf);
        break;
    case 1:
        m_flags44 = (m_flags44 & ~0xf0u) | (value & 0xf0);
        break;
    case 2:
        m_flags44 = (m_flags44 & ~0xf00u) | (value & 0xf00);
        break;
    case 3:
        m_flags44 &= ~0x1000u;
        m_condition50 = 0;
        break;
    case 4:
        m_flags44 &= ~0x1000u;
        m_condition50 = 1;
        break;
    case 5:
        m_condition50 = 2;
        break;
    case 6:
        m_flags44 |= 0x1000;
        m_code58 = value;
        m_condition50 = 2;
        break;
    case 7:
        vf03();
        break;
    }
}

void AttachAllProducation::vf02(AttachChara* chara, float delta) {
    if (chara == nullptr) {
        return;
    }
    RouteBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    RouteQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return;
    }
    if (!m_route08.HasNodes()) {
        if (quest->m_graph440 != nullptr) {
            quest->m_graph440->FillRoute(&m_route08);
        }
        switch (chara->m_move384) {
        case 0:
            m_flags44 = (m_flags44 & ~0xfu) | 1;
            m_condition50 = 0;
            break;
        case 1:
            m_flags44 = (m_flags44 & ~0xfu) | 2;
            m_condition50 = 1;
            break;
        case 2:
            m_flags44 &= ~0xfu;
            m_condition50 = 2;
            break;
        }
    }
    if (!IsRaidBossScaled() || battle->m_loading6f28 != 0) {
        return;
    }
    if (!battle->IsVersus() && !quest->m_session930->HasFlag(0x20, 0)) {
        return;
    }
    if (!(chara->m_flags2f8 & 4) || chara->IsActionDone()) {
        return;
    }
    if ((chara->m_flags2f8 & 0x10) || (chara->m_flags2f8 & 0x8000000) || (chara->m_flags2f8 & 0x80000) ||
        (chara->m_role2d8 & ~2) == 0) {
        return;
    }
    RouteBattle* versus = g_1415681c0;
    if (versus != nullptr && versus->IsVersus() && chara->m_class354 == 9) {
        return;
    }
    if (chara->IsDown()) {
        chara->StandUp();
        if (!chara->IsEventControlled() && (chara->m_flags2fc & 0x800000)) {
            chara->SetGoal(chara->GetCharaCode());
        }
    }
    if (IsRouting(chara)) {
        Route(chara, delta);
    } else if (m_condition50 < 3 && (this->*m_conditions60[m_condition50])(chara, delta)) {
        StartRoute(chara);
    }
}

int AttachAllProducation::CondLost(AttachChara* chara, float delta) {
    return FindTarget(chara, chara->GetCharaCode()) <= -1;
}

int AttachAllProducation::CondFixed(AttachChara* chara, float delta) {
    return (m_flags44 >> 12) & 1;
}

int AttachAllProducation::CondNone(AttachChara* chara, float delta) {
    if (FindTarget(chara, chara->GetCharaCode()) <= -1 && !chara->IsBusy()) {
        return 1;
    }
    return 0;
}

int AttachAllProducation::FindTarget(AttachChara* chara, int code) {
    int result = -1;
    int best = !(m_flags44 & 0x10) ? -9999 : 9999;
    float bestLife = m_flags44 & 0x100 ? 1000.0f : -1000.0f;
    RouteQuestSystem* quest = g_1415681b8;
    if (quest == nullptr) {
        return result;
    }
    int count = quest->GetCastCount();
    MapRoute route;
    if (quest->m_graph440 != nullptr) {
        quest->m_graph440->FillRoute(&route);
    }
    for (int i = 0; i < count; i++) {
        AttachChara* cast = quest->GetCast(i);
        if (cast == nullptr || chara->GetPlayerIndex() == cast->GetPlayerIndex()) {
            continue;
        }
        if (!(cast->m_flags2f8 & 0x20)) {
            continue;
        }
        if (cast->IsActionDone() && !cast->IsActionReady()) {
            continue;
        }
        int state = cast->m_state358;
        if (state == 2 || state == 5 || state == 6) {
            continue;
        }
        if ((m_flags44 & 1) && !cast->IsLeaving()) {
            continue;
        }
        if ((m_flags44 & 2) && cast->m_kind2dc == chara->m_kind2dc) {
            continue;
        }
        if ((m_flags44 & 4) && cast->m_kind2dc != chara->m_kind2dc) {
            continue;
        }
        if (cast->m_kind2dc == 0 || !(cast->m_flags2f8 & 4)) {
            continue;
        }
        int from = chara->GetCharaCode();
        int to = cast->GetCharaCode();
        if (code != -1) {
            if (code != cast->GetCharaCode()) {
                continue;
            }
            to = code;
        } else if (quest->m_graph440 == nullptr || !quest->m_graph440->FindRoute(&route, from, to)) {
            continue;
        }
        int distance = quest->m_graph440 != nullptr ? quest->m_graph440->GetDistance(from, to) : -1;
        float life = cast->m_life308 / cast->m_lifeMax314 * 100.0f;
        int player = cast->GetPlayerIndex();
        if (code == -1) {
            if (m_flags44 & 0x10) {
                if (distance > best) {
                    continue;
                }
            } else if (m_flags44 & 0x20) {
                if (distance < best) {
                    continue;
                }
            }
        }
        if (m_flags44 & 0x100) {
            if (life >= bestLife) {
                continue;
            }
        } else if (m_flags44 & 0x200) {
            if (life <= bestLife) {
                continue;
            }
        }
        RouteBattle* battle = g_1415681c0;
        if (battle != nullptr) {
            int side = battle->GetSide(chara->GetTeam());
            if (battle->IsVersus()) {
                int other = side == 1;
                if (quest->GetLeaderCode(side) == cast->GetCharaCode()) {
                    continue;
                }
                if (quest->GetSubLeaderCode(other + 1) == cast->GetCharaCode()) {
                    continue;
                }
                if (quest->GetLeaderCode(other + 1) == cast->GetCharaCode() &&
                    !battle->IsAllied(chara->GetTeam(), cast->GetTeam())) {
                    continue;
                }
            }
        }
        result = player;
        best = distance;
        bestLife = life;
    }
    return result;
}

}  // namespace Attach
}  // namespace Quest
}  // namespace Game
}  // namespace XG
