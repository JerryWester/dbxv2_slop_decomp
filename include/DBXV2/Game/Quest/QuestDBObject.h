#pragma once

#include <string>
#include "Game/Quest/QuestObject.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestDBObject (vtable dat_141109198): a dragon ball placed on the quest
// field. It follows the position the battle system's dragon ball manager
// (+0x4a70) keeps for ball m_index90. GUESS: method and member names.
// The quest-script item tables a handed-in dragon ball updates. GUESS: names.
struct DragonBallQuestView {
    unsigned char m_unknown000[0x918];
    void* m_items918;
    void* m_unk920;
    unsigned char m_unknown928[0x930 - 0x928];
    void* m_unk930;
};
extern DragonBallQuestView* g_1415681b8;
void sub_140803040(void* table, int item);
void sub_140800bc0(void* items, int item);

// Shared by QuestDBObject::Collect and QuestDBCollectObject::OnPickUp.
inline void GrantDragonBallItem(int item) {
    DragonBallQuestView* quest = g_1415681b8;
    if (void* items = quest->m_items918) {
        if (quest->m_unk920) {
            sub_140803040(quest->m_unk920, item);
            sub_140800bc0(items, item);
        }
    }
}

class QuestDBObject : public QuestObject {
public:
    QuestDBObject();                              // 0x1407b3b20
    ~QuestDBObject() override;                    // deleting 0x1407b3ba0
    void Create() override;                       // 0x1407b3cb0
    void Release() override { QuestObject::Release(); }  // ICF 0x1407b37f0
    void Update(float elapsed) override;          // 0x1407b3d60
    void Draw(Eva::EmDrawContext* ctx) override;  // 0x1407b3c70
    int vf08() override;                          // 0x1407b3d00

    void Collect(int item);                               // 0x1407b3ab0
    int Setup(int index, const Eva::EmVector& position);  // 0x1407b3c00
    int Remove(int index);                                // 0x1407b3d20

    int m_index90;              // +0x90
    Eva::EmVector m_unka0;      // +0xa0
    std::string m_nameb0;       // +0xb0
    int m_placedd0;             // +0xd0
};
static_assert(sizeof(QuestDBObject) == 0xe0, "observed layout end");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
