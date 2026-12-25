#pragma once

#include <vector>
#include "Game/Quest/QuestObject.h"
#include "XG/Monitor.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestObjectManager (vtable dat_1411120a8), at +0x918 of the quest: owns
// the objects on the map in a mission (dragon balls, things to pick up,
// characters to talk to). GUESS: names of methods and members.
class QuestObjectManager {
public:
    QuestObjectManager();            // 0x1408008e0
    virtual ~QuestObjectManager();   // inlined into the deleting 0x140800970

    void Add(QuestObject* object);         // 0x140800b40, takes ownership
    void MarkCollected(int ball);          // 0x140800bc0
    // A ball with that number lies on the map, or was collected before.
    int IsUsed(int ball);                  // 0x140800c30
    void RequestRemove(QuestObject* object);  // 0x140800d30, deleted by RemoveRequested
    void Clear();                          // 0x140800db0
    void ClearExcept(QuestObject* object);  // 0x140800e50
    void Release();                        // 0x140800f40
    int GetCollected(int index);           // 0x1408010c0
    int GetCollectedCount();               // 0x1408010f0
    int FindTouched(int player);           // 0x140801100
    int IsCollected(int ball);             // 0x1408012a0
    int IsReady();                         // 0x1408012f0
    // The characters of that kind say and show something.
    void SetTalk(int chara, int state, int sound, int kind);  // 0x140801350
    void RemoveRequested();                // 0x1408014e0
    QuestObject* sub_1408015c0(int index);  // not read: null when out of range

    int GetCount() const { return static_cast<int>(m_objects08.size()); }

private:
    QuestObject* GetObjectInline(int index);  // expanded in IsUsed and FindTouched

    std::vector<QuestObject*> m_objects08;  // +0x08
    std::vector<QuestObject*> m_removed20;  // +0x20
    std::vector<int> m_collected38;         // +0x38
    int m_touched50;                        // +0x50, -1: none
    int m_unk54;                            // +0x54
    int m_unk58;                            // +0x58
    int m_unk5c;                            // +0x5c
    XG::Monitor m_monitor60;                // +0x60
};
static_assert(sizeof(QuestObjectManager) == 0x88, "observed layout end");

// The object at +0x920 of the quest that places the objects. GUESS: name; only
// the two functions for dragon balls are written.
struct QuestObjectPlacer {
    int PlaceBall(int ball, const Eva::EmVector* position);  // 0x140801af0
    int RemoveBall(int ball);                                // 0x140803040
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
