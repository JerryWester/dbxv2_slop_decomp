#pragma once

namespace XG {
namespace Game {
namespace Quest {

// GUESS: name. A cast of the quest (an EventCast's character).
struct QuestCast;

// RTTI QuestCateInterface (vtable dat_14110a648): the per-category behaviour
// of the current quest (story, raid, high level, TTL and so on). The quest
// system creates one (0x18 bytes) for the quest's category and passes it the
// quest's sub-type. Every slot of the interface itself is an empty default.
// GUESS: slot names and parameters.
class QuestCateInterface {
public:
    explicit QuestCateInterface(int type) : m_unknown08(0), m_unknown0c(0), m_type10(type) {}
    virtual ~QuestCateInterface() {}

    virtual int vf01() { return 1; }
    virtual void vf02() {}
    // GUESS: called when a cast enters the quest (the player raids take the
    // second argument as the boss when it carries the boss flag).
    virtual void vf03(void* owner, QuestCast* cast) {}
    virtual void vf04() {}
    virtual void vf05() {}
    virtual void vf06(float delta) {}
    virtual void vf07() {}
    virtual void vf08() {}
    virtual void vf09() {}
    virtual void vf10() {}
    virtual void vf11() {}
    virtual void vf12() {}
    virtual void vf13() {}
    virtual void vf14() {}
    virtual int vf15() { return 1; }
    virtual void vf16() {}
    virtual void vf17() {}

protected:
    // The large shot of a raid boss (its skills "ORD" and "CKD"), kept by
    // QuestHighLevelCategory::UpdateTarget. The shot is the Shot::Actor that
    // the battle keeps for the fighter (+0xd140). GUESS: names.
    struct BossState {
        unsigned int m_isShotOut : 1;     // the shot is or was active in this skill
        unsigned int m_isHitByShot : 1;   // a large shot has hit the boss, it falls (action 0x126)
        unsigned int m_isShotOver : 1;    // the shot is no longer active
        unsigned int m_isShotUnbroken : 1;  // and its HP are not below 0
    };
    union {
        int m_unknown08;  // +0x08
        BossState m_state08;
    };
    int m_unknown0c;    // +0x0c: the bits of +0x08 before (seen in the readers)
    int m_type10;       // +0x10: the quest's sub-type
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
