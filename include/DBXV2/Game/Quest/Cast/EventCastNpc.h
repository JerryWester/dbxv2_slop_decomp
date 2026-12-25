#pragma once
#include "Game/Quest/Cast/EventCast.h"

namespace XG {
namespace Game {
namespace Quest {
class QuestNpcObject;

namespace Cast {
struct CastVfxOwner;

// RTTI EventCastNpc (vtable dat_14110db68, 152 slots, 0x4c0 bytes): a cast
// member that stands on the map as a character to talk to (state 2). Its
// body there is a QuestNpcObject. It can give way to the fighter that shares
// its team number (Replace). GUESS: slot and field names.
class EventCastNpc : public EventCast {
public:
    EventCastNpc();                                     // 0x1407d9d40
    ~EventCastNpc() override;                           // 0x1407d9dd0; deleting 0x1407d9de0

    void vf02(void* party) override;                    // 0x1407d9fd0
    void vf11(float delta) override;                    // 0x1407da850, not read
    void JoinAlly() override { m_flags2f8.b29 = 1; }    // 0x1407d9e30
    void vf22() override { m_flags2f8.b29 = 0; }        // 0x1407d9fc0
    Battle::Mob* vf37() override;                       // 0x1407d9e80: the fighter behind the character
    QuestNpcObject* vf38() override;                    // 0x1407d9ef0: the character on the map
    int vf95() override { return m_value470; }          // folded, 0x140498be0
    int vf96() override { return m_value474; }          // 0x1407d9fb0
    int vf97() override { return m_value478; }          // 0x1407da0d0
    int vf98() override;                                // 0x1407da0e0, not read
    void vf103(int value) override { m_value470 = value; }  // folded, 0x1403f8ff0
    void vf104(int value) override { m_value474 = value; }  // 0x1407da840
    void vf105() override {                             // 0x1407d9e60
        m_flags2f8.b30 = 1;
        m_flags2f8.b31 = 1;
        m_value478 = 1;
    }
    void vf106() override {                             // 0x1407d9e40
        m_flags2f8.b30 = 0;
        m_flags2f8.b31 = 0;
        m_value478 = 0;
    }
    void vf107() override;                              // 0x1407da280: replaces it by the fighter
    void vf119(int owner) override {}
    void vf130(int id, int value) override;             // 0x1407da240: the player has done it
    // Plays an effect on the character. position, axis: at the place and in
    // the direction of the character instead of zero.
    virtual void vf151(CastVfxOwner* owner, int type, int id, int effect, int position, int axis);  // 0x1407da6a0

    int m_value470;       // value of its record in the layout file
    int m_value474;
    int m_value478;
    int m_players47c[14];  // set by vf130
};
static_assert(sizeof(EventCastNpc) == 0x4c0, "ends at 0x4b4, aligned to 16");

// RTTI EventCastNpcCharaAnim (vtable dat_14110e0b8): the cast member of a
// character with one motion (state 6).
class EventCastNpcCharaAnim : public EventCastNpc {
public:
    EventCastNpcCharaAnim();              // 0x1407da930
    ~EventCastNpcCharaAnim() override {}  // deleting 0x1407da960
};

// RTTI EventCastShenron (vtable dat_14110eb30): the cast member of Shenron
// (state 5).
class EventCastShenron : public EventCastNpc {
public:
    EventCastShenron();              // 0x1407db480
    ~EventCastShenron() override {}  // deleting 0x1407db4b0
};

}  // namespace Cast
}  // namespace Quest
}  // namespace Game
}  // namespace XG
