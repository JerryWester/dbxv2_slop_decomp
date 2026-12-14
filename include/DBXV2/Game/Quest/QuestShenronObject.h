#pragma once

#include "Game/Battle/ShenronVfxOwner.h"
#include "Game/Quest/QuestNpcObject.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestShenronObject (vtable dat_14110a130): the Shenron quest NPC. It
// owns a ShenronVfxOwner bound to its chara and, while the quest runs the
// Shenron mode (kind 6), registers itself with that mode's dragon.
// GUESS: method names.
class QuestShenronObject : public QuestNpcObject {
public:
    QuestShenronObject();                           // 0x1407c2c10
    ~QuestShenronObject() override { Release(); }   // inlined into the deleting 0x1407c2c90
    void Create() override;                         // [1] 0x1407c2ea0
    // [2] 0x1407c2de0; inlined into the destructor.
    void Release() override;
    void vf03() override;                           // [3] 0x1407c2eb0

    Battle::ShenronVfxOwner* m_vfxOwnere0;  // +0xe0
};
static_assert(sizeof(QuestShenronObject) == 0xf0, "observed layout end");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
