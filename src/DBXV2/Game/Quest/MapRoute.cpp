#include "Game/Quest/MapRoute.h"

namespace XG {
namespace Game {
namespace Quest {

MapRoute::MapRoute() {
}

inline MapRoute::~MapRoute() {
    Release();
}

inline void MapRoute::ResetNodes() {
    if (m_count08 < 0) {
        return;
    }
    for (int i = 0; i < m_count08; i++) {
        if (m_nodes10[i] != nullptr) {
            m_nodes10[i]->Reset();
        }
    }
    m_stack28.Clear();
}

void MapRoute::Clear() {
    ResetNodes();
}

void MapRoute::Build(int count) {
    if (count == 0) {
        return;
    }
    Release();
    m_count08 = count;
    for (int i = 0; i < m_count08; i++) {
        m_nodes10.push_back(XG_NEW RouteNode);
    }
    ResetNodes();
}

void MapRoute::Release() {
    for (int i = 0; i < m_count08; i++) {
        if (m_nodes10[i] != nullptr) {
            delete m_nodes10[i];
        }
    }
    m_nodes10.clear();
    m_stack28.Clear();
    m_count08 = 0;
}

RouteNode* MapRoute::GetNode(int index) {
    if (index >= 0 && index < m_count08) {
        return m_nodes10[index];
    }
    return nullptr;
}

int MapRoute::HasSteps() {
    return m_stack28.GetCount() != 0;
}

int MapRoute::HasNodes() {
    return m_nodes10.size() != 0;
}

int MapRoute::Pop() {
    if (m_stack28.GetCount() == 0) {
        return -1;
    }
    return m_stack28.Pop();
}

void MapRoute::Push(int node) {
    if (node < 0) {
        return;
    }
    m_stack28.Push(node);
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
