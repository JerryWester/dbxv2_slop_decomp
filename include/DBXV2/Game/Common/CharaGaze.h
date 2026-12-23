#pragma once

namespace XG {
namespace Game {
namespace Common {

class IChara;

// Where the eyes of a character look, and the way there: the pictures of the
// pupils move over the eyeballs. The class has no RTTI. GUESS: all names.
// Fighters (Battle::MobSub63F0 adds one member), the actors of a cutscene
// (ActorChara::Aura) and the lobby characters (LobbyCharaUnkadc) hold one.
struct CharaGaze {
    // Nine directions: right, ahead and left in the picture, for up, level
    // and down.
    enum { DIRECTION_NUM = 9, DIRECTION_AHEAD = 4 };

    void Reset();                 // 0x1402a2290
    int IsActive() const;         // 0x1402a22b0
    void Advance(float seconds);  // 0x1402a22c0

    int m_active00;    // +0x00
    int m_unk04;       // +0x04 first argument of all three setters, not read here
    int m_from08;      // +0x08 direction at the start
    int m_to0c;        // +0x0c direction at the end
    float m_from10;    // +0x10 how far the eyes turn at the start, 1: all the way
    float m_to14;      // +0x14 and at the end
    float m_time18;    // +0x18 frames that are left of the turn
    float m_frames1c;  // +0x1c frames of the turn
    float m_hold20;    // +0x20 frames until the gaze ends, counted from the start
    float m_elapsed24; // +0x24 frames since the start
};

// Moves the pictures of the pupils in the materials of the face.
void ApplyGaze(IChara* chara, const CharaGaze* gaze);  // 0x1402a1fe0

}  // namespace Common
}  // namespace Game
}  // namespace XG
