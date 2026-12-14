#include "Game/Quest/MapNode.h"
#include "Game/Quest/MapRoute.h"

namespace XG {
namespace Game {
namespace Quest {

MapNode* RouteNode::GetParent() {
    return m_parent00;
}

float RouteNode::GetTotal() {
    return m_estimate0c + m_step08 + m_cost10;
}

MapNode::MapNode() {
    m_index08 = 0;
    m_linkCount10 = 0;
    m_cost14 = -1.0f;
    for (int i = 0; i < 9; i++) {
        m_links18[i] = nullptr;
    }
}

MapNode::~MapNode() {
    for (int i = 0; i < 9; i++) {
        m_links18[i] = nullptr;
    }
    m_linkCount10 = 0;
}

MapNode* MapNode::GetLink(int index) {
    if (m_linkCount10 != 0 && index >= 0 && index < m_linkCount10) {
        return m_links18[index];
    }
    return nullptr;
}

int MapNode::IsId(int id) {
    if (m_id0c == -1) {
        return 0;
    }
    return m_id0c == id;
}

int MapNode::IsSame(MapNode* other) {
    if (other != nullptr && m_id0c != -1 && other->m_id0c != -1) {
        return m_id0c == other->m_id0c;
    }
    return 0;
}

void MapNode::AddLink(MapNode* node) {
    if (m_linkCount10 != 9) {
        m_links18[m_linkCount10] = node;
        m_linkCount10++;
    }
}

void MapNode::SetCost(float cost) {
    m_cost14 = cost;
}

void MapNode::Init(int id, int index) {
    m_id0c = id;
    m_index08 = index;
    m_cost14 = -1.0f;
    for (int i = 0; i < 9; i++) {
        m_links18[i] = nullptr;
    }
    m_linkCount10 = 0;
}

}  // namespace Quest
}  // namespace Game
}  // namespace XG
