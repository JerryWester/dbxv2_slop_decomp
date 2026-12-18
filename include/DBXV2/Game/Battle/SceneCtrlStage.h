#pragma once
#include <string>
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "Game/Battle/CharacterFileHandle.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI SceneCtrlStage (vtable 0x140f966b0, base XG::Singleton<SceneCtrlStage>,
// 1 slot: deleting dtor 0x140240940, 0x20 bytes):
// loads, checks readiness, mounts, and releases the battle stage .spm files
// (main stage, optional BFttl stage, and Common.spm).
// GUESS: method and member names.
class SceneCtrlStage : public XG::Singleton<SceneCtrlStage> {
public:
    SceneCtrlStage();            // 0x1402407b0
    virtual ~SceneCtrlStage();   // deleting 0x140240940

    void Initialize();                   // empty (ICF-folded to 0x14001f580)
    void Update();                       // empty (ICF-folded to 0x14001f580)
    void Release();                      // 0x1402409e0
    int IsLoaded();                      // 0x140240a30
    void Request(const int* stageId);    // 0x140240ad0
    void Setup();                        // 0x140240cd0
    void SetupAlt();                     // 0x140240d60

    CharacterFileHandle* m_stageFile08;  // +0x08
    CharacterFileHandle* m_ttlFile10;    // +0x10
    CharacterFileHandle* m_commonFile18; // +0x18
};
static_assert(sizeof(SceneCtrlStage) == 0x20, "SceneCtrlStage size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
