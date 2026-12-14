#pragma once

#include "Game/Quest/QuestNpcObject.h"

namespace XG {
namespace Game {
namespace Quest {

// RTTI QuestNpcCharaAnimObject (vtable dat_141109d58): a quest NPC that holds
// one chara motion instead of the talk idle. The quest object factory
// (sub_140802700) creates it for layout kind 7 (0xf0 bytes) and passes the
// record's motion id to SetMotionId.
// GUESS: method and member names.
class QuestNpcCharaAnimObject : public QuestNpcObject {
public:
    QuestNpcCharaAnimObject();                      // 0x1407bfff0
    ~QuestNpcCharaAnimObject() override {}          // inlined into the deleting 0x1407c0020
    void vf03() override;                           // [3] 0x1407c0080: rebuild, then play the motion
    void SetMotionId(int motion);                   // 0x1407c0070

private:
    int m_motione0;
};
static_assert(sizeof(QuestNpcCharaAnimObject) == 0xf0, "factory allocation size");

}  // namespace Quest
}  // namespace Game
}  // namespace XG
