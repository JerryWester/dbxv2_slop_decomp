#pragma once
#include "XG/Heap.h"
#include "XG/Singleton.h"
#include "render_pass_x64/XG/SingletonObj.h"

namespace XG {
namespace Game {
namespace Battle {

// RTTI SceneCtrl (vtable 0x140f965e0, base XG::Singleton<SceneCtrl>,
// 1 slot: deleting dtor 0x1402404e0, 0x18 bytes):
// owns the battle scene singleton list (currently SceneCtrlStage) and
// forwards stage load/release/setup/update calls.
// GUESS: method and member names.
class SceneCtrl : public XG::Singleton<SceneCtrl> {
public:
    SceneCtrl();                          // 0x140240410
    virtual ~SceneCtrl() { Finalize(); }  // deleting 0x1402404e0

    void Finalize();                      // 0x140240540
    void Initialize();                    // 0x140240620
    int IsStageLoaded();                  // 0x140240730
    void RequestStage(const int* stageId);// 0x140240750
    void ReleaseStage();                  // 0x140240760
    int SetupStage();                     // 0x140240770
    void Update();                        // 0x140240790

    int m_initialized08;                  // +0x08
    int m_pad0c;                          // +0x0c
    SingletonObjList* m_objs10;           // +0x10
};
static_assert(sizeof(SceneCtrl) == 0x18, "SceneCtrl size");

}  // namespace Battle
}  // namespace Game
}  // namespace XG
