#include "Game/Quest/MapNode.h"
#include "Game/Quest/MapRoute.h"
#include "XG/Heap.h"

void xv2p_DprintfPatched2(const char* format, ...);

namespace XG {
namespace Game {
namespace Quest {

// GUESS: names. The battle stage's gate table.
struct MapGate {
    int m_unknown00;
    int m_unknown04;
    int m_to08;  // stage the gate leads to
};
struct MapGateTable {
    MapGate* GetGate(int stage, int index);  // xv2p_StageGtGetGate
};
struct MapBattle {
    unsigned char m_unknown0000[0x6f38];
    MapGateTable m_gates6f38;
};
extern MapBattle* g_1415681c0;

int IsGateOpen(int from, int to);  // sub_140817950

static inline float AbsCost(float value) {
    *reinterpret_cast<unsigned int*>(&value) &= 0x7fffffff;
    return value;
}

inline void MapGraph::Free() {
    if (m_nodes08 != nullptr) {
        delete[] m_nodes08;
        m_nodes08 = nullptr;
    }
    m_count00 = 0;
}

MapGraph::~MapGraph() {
    Free();
}

void MapGraph::Release() {
    Free();
}

void MapGraph::FillRoute(MapRoute* route) {
    if (route != nullptr && m_count00 > 0) {
        route->Build(m_count00);
        route->Clear();
    }
}

int MapGraph::GetDistance(int from, int to) {
    int start = 0;
    int end = 0;
    MapNode* node = FindNode(from);
    if (node == nullptr) {
        return -1;
    }
    Search(node);
    for (int i = 0; i < m_count00; i++) {
        MapNode* other = &m_nodes08[i];
        if (other->GetId() == from) {
            start = static_cast<int>(other->GetCost());
        }
        if (other->GetId() == to) {
            end = static_cast<int>(other->GetCost());
        }
    }
    return end - start;
}

void MapGraph::Setup(const short* stages) {
    Free();
    if (stages == nullptr) {
        return;
    }
    int count = 0;
    for (int i = 0; i < 16; i++) {
        if (stages[i] != -1) {
            count++;
        }
    }
    m_count00 = count;
    if (count == 0) {
        xv2p_DprintfPatched2("QXD RegistStage None");
        return;
    }
    m_nodes08 = XG_NEW MapNode[count];
    int added = 0;
    for (long long i = 0; i < 16; i++) {
        int stage = stages[i];
        if (stage != -1) {
            m_nodes08[added].Init(stage, added);
            added++;
        }
    }
    MapBattle* battle = g_1415681c0;
    if (battle == nullptr) {
        return;
    }
    for (int i = 0; i < m_count00; i++) {
        MapNode* node = &m_nodes08[i];
        int id = node->GetId();
        for (unsigned int j = 0; j < 9; j++) {
            MapGate* gate = battle->m_gates6f38.GetGate(id, j);
            if (gate != nullptr) {
                int to = gate->m_to08;
                for (int k = 0; k < added; k++) {
                    if (m_nodes08[k].IsId(to)) {
                        node->AddLink(&m_nodes08[k]);
                    }
                }
            }
        }
    }
    for (int i = 0; i < m_count00; i++) {
        m_nodes08[i].SetCost(-1.0f);
    }
}

int MapGraph::FindRoute(MapRoute* route, int from, int to) {
    if (route == nullptr || m_count00 <= 0) {
        return 0;
    }
    route->Clear();
    MapNode* current = FindNode(from);
    MapNode* goal = FindNode(to);
    if (current == nullptr || goal == nullptr) {
        return 0;
    }
    if (current->IsSame(goal)) {
        return 1;
    }
    Search(current);
    float estimate = Estimate(static_cast<int>(goal->GetCost()), static_cast<int>(current->GetCost()));
    RouteNode* first = route->GetNode(current->GetIndex());
    first->SetParent(nullptr);
    first->SetStep(0.0f);
    first->SetEstimate(estimate);
    first->SetState(2);
    float best = 999.0f;
    int found = 0;
    for (;;) {
        RouteNode* step = current != nullptr ? route->GetNode(current->GetIndex()) : nullptr;
        if (step == nullptr) {
            break;
        }
        MapNode* node = current;
        if (node->IsSame(goal)) {
            found = 1;
            break;
        }
        step->SetState(1);
        int moved = 0;
        for (int i = 0; i < node->GetLinkCount(); i++) {
            MapNode* link = node->GetLink(i);
            if (link == nullptr) {
                continue;
            }
            RouteNode* next = route->GetNode(link->GetIndex());
            if (next == nullptr || !IsGateOpen(node->GetId(), link->GetId())) {
                continue;
            }
            switch (next->GetState()) {
            case 0: {
                float cost = Estimate(static_cast<int>(goal->GetCost()), static_cast<int>(link->GetCost()));
                if (link->IsSame(goal)) {
                    cost = 0.0f;
                }
                next->SetParent(nullptr);
                next->SetEstimate(cost);
                next->SetStep(0.0f);
                next->SetState(2);
            }
                // fall through
            case 2:
                next->SetCost(step->GetCost() + 1.0f);
                if (best >= next->GetTotal()) {
                    moved = 1;
                    next->SetParent(node);
                    best = next->GetTotal();
                    current = link;
                }
                break;
            }
        }
        if (!moved) {
            current = step->GetParent();
        }
    }
    if (found) {
        while (current != nullptr) {
            route->Push(current->GetId());
            RouteNode* back = route->GetNode(current->GetIndex());
            if (back == nullptr) {
                break;
            }
            current = back->GetParent();
        }
    }
    return found;
}

void MapGraph::Spread(MapNode* node, MapNode* from) {
    if (node == nullptr) {
        return;
    }
    if (node->GetCost() < 0.0f) {
        node->SetCost(0.0f);
    }
    if (node->GetLinkCount() == 0) {
        node->SetCost(9999.0f);
        return;
    }
    int spread[9] = {};
    for (int i = 0; i < node->GetLinkCount(); i++) {
        MapNode* link = node->GetLink(i);
        if (link != nullptr && link != from && link->GetCost() < 0.0f) {
            link->SetCost(node->GetCost() + 1.0f);
            spread[i] = 1;
        }
    }
    for (int i = 0; i < node->GetLinkCount(); i++) {
        MapNode* link = node->GetLink(i);
        if (link != nullptr && link != from && spread[i] != 0) {
            Spread(link, node);
        }
    }
}

void MapGraph::Search(MapNode* start) {
    for (int i = 0; i < m_count00; i++) {
        m_nodes08[i].SetCost(-1.0f);
    }
    if (start != nullptr) {
        Spread(start, nullptr);
    }
    for (int i = 0; i < m_count00; i++) {
        Spread(&m_nodes08[i], nullptr);
    }
}

float MapGraph::Estimate(int cost, int other) {
    float distance = static_cast<float>(cost - other);
    if (distance == 0.0f) {
        return 1.0f;
    }
    return AbsCost(distance);
}

MapNode* MapGraph::FindNode(int id) {
    if (id != -1 && m_nodes08 != nullptr) {
        for (int i = 0; i < m_count00; i++) {
            MapNode* node = &m_nodes08[i];
            if (node->IsId(id)) {
                return node;
            }
        }
    }
    return nullptr;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
