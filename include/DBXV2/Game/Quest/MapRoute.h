#pragma once
#include <string.h>
#include <vector>
#include "XG/Heap.h"
#include "Game/Quest/MapNode.h"

namespace XG {
namespace Game {
namespace Quest {

// The search state of one map node (0x18 bytes). GUESS: names; the
// constructor, reset and setters are folded with other classes' code.
struct RouteNode {
    RouteNode();   // sub_14004c200
    void Reset();  // sub_1406a4160

    MapNode* GetParent();             // 0x1407cbea0
    float GetTotal();                 // 0x1407cbeb0
    void SetParent(MapNode* parent);  // folded: sub_140104980
    void SetStep(float step);         // folded: sub_14017aaf0
    void SetEstimate(float cost);     // folded: sub_14017ab00
    float GetCost();                  // folded: sub_14017aad0
    void SetCost(float cost);         // folded: sub_14017ab70
    void SetState(int state);         // folded: sub_14017ab20
    int GetState();                   // folded: sub_1400431e0

    MapNode* m_parent00;
    float m_step08;
    float m_estimate0c;
    float m_cost10;
    int m_state14;  // 0: new, 1: closed, 2: open
};

// Growable stack (data +0, capacity +8, count +0xc). GUESS: name.
template <class T>
struct RouteStack {
    RouteStack() {
        m_data = XG_NEW T[10];
        m_capacity = 10;
        m_count = 0;
    }
    ~RouteStack() {
        if (m_data) {
            HeapFree(m_data);
        }
    }
    unsigned int GetCount() const { return m_count; }
    void Clear() { m_count = 0; }
    T& Pop() {
        unsigned int count = m_count;
        T* top = m_data;
        if (count != 0) {
            count--;
            m_count = count;
            top = &top[count];
        }
        return *top;
    }
    void Push(const T& value) {
        if (m_count == m_capacity) {
            unsigned int capacity = m_capacity * 2;
            T* data = XG_NEW T[capacity];
            m_capacity = capacity;
            m_count = m_count < capacity ? m_count : capacity;
            memcpy(data, m_data, m_count * sizeof(T));
            delete[] m_data;
            m_data = data;
        }
        m_data[m_count] = value;
        m_count++;
    }

    T* m_data;
    unsigned int m_capacity;
    unsigned int m_count;
};

// RTTI MapRoute (vtable dat_14110be48): a route through the quest map. Owns
// one RouteNode per map node and a stack of node ids that the map graph fills
// (MapGraph::FindRoute) and the walker pops. GUESS: method names.
class MapRoute {
public:
    MapRoute();           // 0x1407cc030
    virtual ~MapRoute();  // 0x1407cc090; deleting 0x1407cc0d0

    void Clear();              // 0x1407cc140: reset every node, empty the stack
    void Build(int count);     // 0x1407cc1a0: one node per map node
    void Release();            // 0x1407cc270: free the nodes
    RouteNode* GetNode(int index);  // 0x1407cc2f0
    int HasSteps();            // 0x1407cc310: the stack is not empty
    int HasNodes();            // 0x1407cc320
    int Pop();                 // 0x1407cc340: next node id, -1 when empty
    void Push(int node);       // 0x1407cc370

private:
    void ResetNodes();

    int m_count08 = 0;
    std::vector<RouteNode*> m_nodes10;
    RouteStack<int> m_stack28;  // node ids
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
