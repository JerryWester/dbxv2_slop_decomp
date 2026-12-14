#pragma once

#include "Game/Battle/CharacterFileTable.h"
#include "Eva/EmMath.h"
#include "XG/Singleton.h"

namespace XG {
namespace Game {
namespace Quest {

struct QstMap;
struct QstMapNode;

// RTTI QSTResourceManager (vtable dat_14110a440; Singleton base vtable
// dat_14110a430, instance dat_14157f160): loads the current stage's quest
// map (data/stage/<code>_QST.map) and answers locator queries on it.
// GUESS: names.
class QSTResourceManager : public Singleton<QSTResourceManager> {
public:
    QSTResourceManager();  // 0x1407c34c0
    virtual ~QSTResourceManager() {}  // deleting 0x1407c3570

    void Release();  // 0x1407c35d0
    // Finds the locator `name` in `map` (the loaded quest map when null) and
    // returns its position and facing (forward axis, w = 1).
    QstMapNode* GetLocator(const char* name, QstMap* map, Eva::EmVector* pos,
                           Eva::EmVector* dir);  // 0x1407c3610
    int IsReady();    // 0x1407c36e0
    void Load();      // 0x1407c3730
    void Start();     // 0x1407c3870
    void Update();    // 0x1407c38c0

private:
    Battle::CharacterFileTable m_files08;
    QstMap* m_map28;
    int m_exists30;
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
