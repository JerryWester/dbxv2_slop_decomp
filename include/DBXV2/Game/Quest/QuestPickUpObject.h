#pragma once

#include <string>
#include "Game/Quest/QuestObject.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestPickUpObject (vtable dat_14110a2e0): a quest field object the
// local player collects. While the player is within the pick-up radius and
// the object is on screen, its HUD action marker is enabled; picking it up
// plays the pick-up motion and grants the quest item record m_item90.
// GUESS: method and member names.
class QuestPickUpObject : public QuestObject {
public:
    QuestPickUpObject();                          // 0x1407c2f60
    ~QuestPickUpObject() override;                // deleting 0x1407c2fd0
    void Create() override;                       // 0x1407c3030
    void Release() override { QuestObject::Release(); }  // ICF 0x1407b37f0
    void Update(float elapsed) override;          // 0x1407c3250
    void Draw(Eva::EmDrawContext* ctx) override;  // ICF 0x1407b3c70
    void OnPickUp(int player) override;           // 0x1407c30e0
    void vf15(int arg) override;                  // 0x1407c31f0

    int m_item90;           // +0x90, quest item record id
    int m_in_range94;       // +0x94, marker enabled
    std::string m_name98;   // +0x98
    int m_unkb8;            // +0xb8
    int m_unkbc;            // +0xbc
};
static_assert(sizeof(QuestPickUpObject) == 0xc0, "observed layout end");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
