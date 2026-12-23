#pragma once

namespace XG {
namespace Game {

// The numbers that run through the energy gauges of both players in the first
// minigame of the figure battles. The class has no RTTI. GUESS: all names.
class TtlEnergyCharge {
public:
    TtlEnergyCharge();  // 0x1409526f0

    int GetRate(int team);              // 0x1409529a0, percent; -1 when nothing is in the window
    float GetFrame();                   // 0x1409529f0
    int GetValue(int team, int place);  // 0x140952a00
    void Start(int unk0, unsigned int frames);  // 0x140952a50
    int IsAllStopped();                 // 0x140952c50
    int IsStopRequested(int team);      // 0x140952c80
    int IsStopped(int team);            // 0x140952cf0
    int Stop(int team, int index);      // 0x140952d20
    void Update();                      // 0x140952dd0

    enum { kTeamCount = 2, kPlaceCount = 5, kHitPlace = 3 };
    static const unsigned int kKindCount = 5;
    static const unsigned int kIndexCount = 20;

private:
    // One row of percentages moving past the hit window.
    struct Gauge {
        int m_team;                  // +0x00
        int m_moving;                // +0x04
        unsigned int m_interval;     // +0x08 frames from one place to the next
        unsigned int m_kind;         // +0x0c row of the table
        int m_first;                 // +0x10 index of the first number
        float m_wait;                // +0x14 frames until the next step
        unsigned int m_stop_frame;   // +0x18
        int m_indices[kPlaceCount];  // +0x1c newest first, -1 for an empty place

        Gauge()
            : m_team(-1), m_moving(0), m_interval(0), m_kind(0), m_first(0), m_wait(0.0f), m_stop_frame(0) {
            for (int& index : m_indices) index = -1;
        }
        int GetRate(int place) const;
    };
    static_assert(sizeof(Gauge) == 0x30, "stride of the loops");

    void Step(int team, unsigned int step);  // 0x140952ed0

    Gauge m_gauges[kTeamCount];  // +0x00
    int m_started;               // +0x60
    unsigned int m_frame_count;  // +0x64
    float m_frame;               // +0x68
};
static_assert(sizeof(TtlEnergyCharge) == 0x6c, "member of TtlBattleMinigame_1");

}  // namespace Game
}  // namespace XG
