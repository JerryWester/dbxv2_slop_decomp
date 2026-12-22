#pragma once
#include <vector>
#include "Eva/EmMath.h"
#include "Game/Common/Procedure/Single.h"
#include "XG/Math.h"

namespace XG {
namespace Game {
namespace ContontoTV {

// The sound balance between the television and the lobby. Follows how far the
// camera is from the nearest television and how directly it faces it, and
// blends to a fixed balance for the full screen view.
// RTTI: Volume : Procedure::Single<Volume> : SingleBase. GUESS: member names.
class Volume : public Common::Procedure::Single<Volume> {
public:
    enum Phase {
        kPhase_Off = 0,
        kPhase_FadeToWorld = 1,
        kPhase_FadeToOff = 2,
        kPhase_FadeToScreen = 3,
        kPhase_FadeFromScreen = 4,
        kPhase_World = 5,
        kPhase_Screen = 6,
    };

    // Which balance GetGains returns.
    enum Balance {
        kBalance_World = 0,      // by distance and angle, the lobby fills the rest
        kBalance_WorldOnly = 1,  // the same with the lobby's music silent
        kBalance_Screen = 2,     // only the television
        kBalance_Off = 3,        // only the lobby
        kBalance_All = 4,
        kBalance_None = 5,
    };

    struct Gains {
        float television;  // +0x00
        float music;       // +0x04
        float unknown08;   // +0x08
        float unknown0c;   // +0x0c
    };

    Volume();             // 0x1402fdbe0
    ~Volume() override;  // 0x1402fdcf0, inline in the .cpp

    void LeaveScreen();                 // 0x1402fdde0
    void Stop();                        // 0x1402fdea0
    void Reset();                       // 0x1402fdf50
    const Gains& GetCurrentGains() const;  // 0x1402fe0a0
    void Load();                        // 0x1402fe0b0
    void SetPhase(int phase);           // 0x1402fe100
    void Start(int screen);             // 0x1402fe300
    void EnterScreen();                 // 0x1402fe410
    void Update(float elapsed);         // 0x1402fe4d0

private:
    // One television of the map.
    struct Source {
        Vector4 position;  // +0x00
        Vector4 shape;     // +0x10, x: yaw, y: mean scale of the object
    };

    // The contents of LBY.ctvvmpd.
    struct AngleParam {
        float start;       // +0x00
        float end;         // +0x04
        int curve;         // +0x08
        float outer_gain;  // +0x0c
        float inner_gain;  // +0x10
    };
    struct Param {
        float start;  // +0x00
        float end;    // +0x04
        int curve;    // +0x08
        AngleParam angles[2];  // +0x0c
    };

    // Where the camera is, seen from the nearest television.
    struct Listener {
        int valid;        // +0x00
        float distance;   // +0x04
        float angles[2];  // +0x08, off the television's front, off the view direction
    };

    struct Fade {
        float duration;  // +0x00
        Gains from;      // +0x04
        int to;          // +0x14
    };

    struct Transition {
        Fade fade;       // +0x00
        int next_phase;  // +0x18
        int enabled;     // +0x1c
    };

    int CollectSources();              // 0x1402fe550
    Gains GetGains(int balance);       // 0x1402fe930
    void UpdateListener();             // 0x1402febb0
    void StateFade();                  // 0x1402feed0
    void StateHold();                  // 0x1402ff030

    Param m_param;                  // +0x48
    Listener m_listener;            // +0x7c
    Gains m_gains;                  // +0x8c
    std::vector<Source> m_sources;  // +0xa0
    int m_world_balance;            // +0xb8
    int m_phase;                    // +0xbc
    float m_time;                   // +0xc0
    Transition m_transition;        // +0xc4
};
static_assert(sizeof(Volume) == 0xe8, "Volume size");

}  // namespace ContontoTV
}  // namespace Game
}  // namespace XG
