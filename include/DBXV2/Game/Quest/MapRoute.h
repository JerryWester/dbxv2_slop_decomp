#pragma once

namespace XG {
namespace Game {
namespace Quest {

// RTTI MapRoute (vtable dat_14110be48): a route through the quest map's
// nodes. Holds a vector of node pointers (+0x10) and a stack of node ids
// (+0x28, capacity +0x30, count +0x34) filled by the map graph. Only the
// interface the quest attachments call is declared; the layout stays
// opaque. GUESS: method names.
class MapRoute {
public:
    MapRoute();           // 0x1407cc030
    virtual ~MapRoute();  // 0x1407cc090; deleting 0x1407cc0d0

    void Clear();            // 0x1407cc140: reset every node, empty the stack
    void Build(int count);   // 0x1407cc1a0
    void Release();          // 0x1407cc270: free the nodes
    void* GetNode(int index);  // 0x1407cc2f0
    int HasSteps();          // 0x1407cc310: the stack is not empty
    int HasNodes();          // 0x1407cc320
    int Pop();               // 0x1407cc340: next node id, -1 when empty
    void Push(int node);     // 0x1407cc370

private:
    int m_count08;
    void** m_nodes10;     // node vector: begin, end, capacity end
    void** m_nodesEnd18;
    void** m_nodesCap20;
    int* m_stack28;       // node id stack
    int m_capacity30;
    int m_size34;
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
