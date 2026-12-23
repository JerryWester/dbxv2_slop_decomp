#pragma once
#include <deque>
#include <memory>
#include <unordered_map>

namespace XG { namespace Game {
namespace Sound { class Handle; }
namespace Battle {

// Plays the sounds that the battle display asks for one after the other, a
// member of HudCockpit (+0x235b0). No RTTI. GUESS: method and member names.
class HudSub_39 {
public:
    // A sound that waits or was played.
    struct Request {
        Request() {}
        Request(int cue_, int kind_, float time_) : cue(cue_), kind(kind_), time(time_) {}
        int cue;
        int kind;
        float time;
    };

    HudSub_39();   // 0x1401c8330
    ~HudSub_39();  // 0x1401c8600

    void Push(int cue, int kind);         // 0x1401c8690
    void ApplyVolume();                   // 0x1401c8760, with the second scale
    void Reset();                         // 0x1401c87d0
    void ApplyVolumeUnscaled();           // 0x1401c89b0
    void Update(const float& elapsed);    // 0x1401c8a00

private:
    struct Player {
        Player();
        ~Player();

        Sound::Handle* m_handle00;
        int m_unknown08;
        int m_unknown0c;
        float m_maxWait10;   // older requests are dropped
        float m_minPause14;  // before the same cue of a kind is played again
        float m_clock18;
    };

    static const float kScales[6];  // 0x140f86c20

    void Skip();  // 0x1401c8820, drops the requests that are not played
    void Play(int cue);
    void Stop();

    std::unique_ptr<Player> m_player00;
    std::deque<Request> m_queue08;
    std::unordered_map<int, Request> m_last30;  // the last request of each kind
    int m_bank70;  // -1 for none
    float m_volume74;
    float m_scale78;
    float m_applied7c;
    float m_scale80;
    int m_enabled84;
    float m_pause88;  // since the last sound
};
static_assert(sizeof(HudSub_39) == 0x90, "member of the cockpit");
}}}
