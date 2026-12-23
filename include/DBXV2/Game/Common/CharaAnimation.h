#pragma once
#include "Eva/Animation.h"

namespace XG {
namespace Game {
namespace Common {

// The state of one animation of a character (vtable 0x140f9c280, one per
// entry of Chara's array): what plays, from where to where, and how far it is
// blended in. GUESS: all names besides the class.
class CharaAnimation {
public:
    enum { NODE_NUM = 0x23 };

    enum PlayFlag {
        PLAY_FLAG_KEEP_FRAME = 0x200,  // goes on from the current frame
    };

    enum Flag {
        FLAG_PLAYING = 1,
        FLAG_STARTED = 2,   // the first Update does not advance
        FLAG_FINISHED = 4,
        FLAG_UPDATED = 8,
    };

    struct PlayParameter {
        PlayParameter()
            : id(0), start(0.0f), end(-1.0f), loop_start(-1.0f), loop_end(-1.0f), speed(1.0f), blend(0.0f),
              blend_rate(1.0f), flags(0), unknown24(0) {}

        int id;
        float start;
        float end;         // the length of the animation when negative
        float loop_start;  // no loop when negative
        float loop_end;    // the end when negative
        float speed;
        float blend;       // where the blend starts, 1: no blend
        float blend_rate;
        int flags;         // PlayFlag, others unknown
        int unknown24;
    };

    explicit CharaAnimation(void* resource);  // an EAN_HEADER
    virtual ~CharaAnimation();

    void Stop();
    int IsLoop() const;
    void Play(const PlayParameter& parameter);
    void Play(int id, float frame);
    void SetFrame(float frame);
    void SetSequencer(Eva::AnimationSequencer* sequencer);  // null: the own one
    // Lets the frame that is shown repeat start to end while the time goes on
    // to end of the loop, the loop end of the animation when not positive.
    void SetHold(int enable, float start, float end);
    void SetLoop(int enable, float start, float end);
    int Calculate(float rate);
    void Update(float rate);
    Eva::AnimationSequencer* GetCurrent() const { return m_current; }

    Eva::AnimationSequencer* m_current;       // +0x08
    void* m_unknown10;
    Eva::AnimationSequencer* m_sequencers[2];  // +0x18
    PlayParameter m_play;                     // +0x28
    PlayParameter m_previous;                 // +0x50
    float m_frame78;
    float m_blend7c;        // 0 to 1
    int m_loopCount80;
    float m_speed84;
    float m_loopStart88;    // replaces the loop of m_play when not negative
    float m_loopEnd8c;
    float m_holdFrame90;    // the frame that is shown while m_holdUntila0 lies ahead
    float m_holdStart94;
    float m_holdBase98;
    float m_hold9c;         // negative without a hold
    float m_holdUntila0;
    unsigned int m_flagsa4;  // Flag
    int m_nodeIndicesa8[NODE_NUM];
    float m_unk134;
};
static_assert(sizeof(CharaAnimation) == 0x138, "allocation size");

}  // namespace Common
}  // namespace Game
}  // namespace XG
