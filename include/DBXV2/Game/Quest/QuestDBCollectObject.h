#pragma once

#include "Game/Quest/QuestObject.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestDBCollectObject (vtable dat_141109098): the QUEST_DB_COLLECT
// field object. When a player reaches it, the dragon balls that player
// carries are handed in: each grants its quest item and queues a dragon
// ball network action. GUESS: method and member names.
class QuestDBCollectObject : public QuestObject {
public:
    QuestDBCollectObject();                       // 0x1407b3690
    ~QuestDBCollectObject() override;             // deleting 0x1407b37a0
    void Create() override;                       // 0x1407b3800
    void Release() override { QuestObject::Release(); }  // 0x1407b37f0
    void Update(float elapsed) override;          // 0x1407b3b00
    void OnPickUp(int player) override;           // 0x1407b38e0

};
static_assert(sizeof(QuestDBCollectObject) == 0x90, "no own fields");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
