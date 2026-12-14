#pragma once

namespace XG {
namespace Game {
namespace Quest {

class MapRoute;

// RTTI MapNode (vtable dat_14110bd70, 0x60 bytes): one area of a quest map
// and the gates that link it to other areas. Costs hold the hop count from
// the last search's start. GUESS: names. The one-line getters are folded
// with other classes' accessors.
class MapNode {
public:
    MapNode();           // 0x1407cbec0
    virtual ~MapNode();  // 0x1407cbf10; vector deleting 0x1407cb350

    void Init(int id, int index);      // 0x1407cbff0
    MapNode* GetLink(int index);       // 0x1407cbf50
    int IsId(int id);                  // 0x1407cbf70
    int IsSame(MapNode* other);        // 0x1407cbf90
    void AddLink(MapNode* node);       // 0x1407cbfc0
    void SetCost(float cost);          // 0x1407cbfe0

    int GetIndex();      // folded: 0x140043140
    int GetId();         // folded: 0x1400431a0
    int GetLinkCount();  // folded: 0x1400433d0
    float GetCost();     // folded: 0x1402cc1c0

private:
    int m_index08;
    int m_id0c = -1;
    int m_linkCount10;
    float m_cost14;
    MapNode* m_links18[9];
};

// GUESS: the quest map (quest system +0x440): every registered stage area as
// a MapNode, linked through the stage's gates, with an A* route search.
class MapGraph {
public:
    ~MapGraph();  // 0x1407cb410

    void Release();                                   // 0x1407cb2f0
    void Setup(const short* stages);                  // 0x1407cb530: 16 stage ids, -1 unused
    void FillRoute(MapRoute* route);                  // 0x1407cb3e0
    int GetDistance(int from, int to);                // 0x1407cb470
    int FindRoute(MapRoute* route, int from, int to); // 0x1407cb830

private:
    void Free();
    void Search(MapNode* start);                  // 0x1407cbd50
    void Spread(MapNode* node, MapNode* from);    // 0x1407cbba0
    float Estimate(int cost, int other);          // 0x1407cbe00
    MapNode* FindNode(int id);                    // 0x1407cbe30

    int m_count00;
    MapNode* m_nodes08;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
