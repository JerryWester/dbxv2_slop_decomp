#pragma once
#include <string.h>
#include <vector>
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

// One step of a route (0x18 bytes). GUESS: name; its constructor and reset
// are shared, folded helpers.
struct RouteNode {
    RouteNode();   // sub_14004c200
    void Reset();  // sub_1406a4160
    unsigned char m_data[0x18];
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

// GUESS: the quest map's node graph (quest system +0x440).
struct MapGraph {
    void FillRoute(MapRoute* route);                  // sub_1407cb3e0
    int GetDistance(int from, int to);                // sub_1407cb470
    int FindRoute(MapRoute* route, int from, int to); // sub_1407cb830
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
