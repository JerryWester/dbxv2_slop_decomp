#pragma once
#include "Game/Menu/LoadNormal.h"
#include "Game/Quest/ChangeEvent.h"
#include "XG/Heap.h"

namespace XG {
namespace Game {
namespace Quest {

namespace Event {
class ChangeGate;
class ChangeFade;
class ChangeFadeBlow;
class ChangeRecovery;
}  // namespace Event

// RTTI AreaChange (vtable dat_14110bb68; the quest system owns one). Moves the
// local player between the areas of a quest map: every frame it asks its
// change events which one the player triggers, then runs that event through
// fading out, loading the next area behind a loading screen and fading in
// ("Area Change STATE_IN_START" ... "STATE_OUT_END" in its messages).
class AreaChange {
public:
    // RTTI AreaChange::LoadAreaChange (vtable dat_14110baa8): the loading
    // screen, which can hold its last frame (m_hold250).
    class LoadAreaChange : public Menu::LoadNormal {
    public:
        explicit LoadAreaChange(int kind) : LoadNormal(kind), m_hold250(0) {}
        // Implicit destructor; deleting destructor 0x1407ca160.

        void vf11(Eva::EmDrawContext* context) override;  // 0x1407ca2a0

        unsigned char m_unknown248[0x250 - 0x248];
        int m_hold250;  // +0x250
        unsigned char m_unknown254[0x260 - 0x254];
    };

    enum State {
        kIdle,      // waiting for a change event to trigger
        kWaitNet,   // versus: waiting for the other players to agree
        kInStart,   // the event's enter part (fade out)
        kInEnd,     // switch areas and show the loading screen
        kLoad,      // waiting for the area to start loading
        kLoading,   // waiting for it to finish
        kOutStart,  // the event's leave part (fade in)
        kOutEnd,
    };

    AreaChange();  // 0x1407c9f80
    virtual ~AreaChange() {  // inlined into the deleting destructor 0x1407ca0a0
        m_current08 = nullptr;
        if (m_load50 != nullptr) {
            delete m_load50;
            m_load50 = nullptr;
        }
        for (int i = 0; i < 4; i++) {
            if (m_events30[i] != nullptr) {
                delete m_events30[i];
                m_events30[i] = nullptr;
            }
        }
        m_gate10 = nullptr;
        m_fade18 = nullptr;
        m_blow20 = nullptr;
        m_recovery28 = nullptr;
    }

    void OpenLoad(int kind, int flag8, int flag10);  // 0x1407ca1a0
    void SetLoadWait(int in, int out);               // 0x1407ca2e0
    void LockGate(short gate, int mode);             // 0x1407ca330
    void UnlockGate(short gate);                     // 0x1407ca340
    int Begin(int target, int force);                // 0x1407ca350
    int IsChanging();                                // 0x1407ca470
    int IsInEnd();                                   // 0x1407ca490
    int IsLoadSuspended();                           // 0x1407ca4a0
    int IsGateOpen(int stage, int target);           // 0x1407ca4c0
    int NeedLoad(int kind);                          // 0x1407ca4d0
    void StartOut();                                 // 0x1407ca520
    // kind: 1 fade, 2 fade and move to an object, 3 recover.
    void SetupFade(int player, int value, const char* name, int kind, int type, float fade_out,
                   float fade_in, int skill, int motion);  // 0x1407ca7a0
    void PlayEffect(int stop);                       // 0x1407ca830
    void CloseLoad();                                // 0x1407caa90
    void Update();                                   // 0x1407caaa0

private:
    ChangeEvent* m_current08;          // +0x08: the running event
    Event::ChangeGate* m_gate10;       // +0x10
    Event::ChangeFade* m_fade18;       // +0x18
    Event::ChangeFadeBlow* m_blow20;   // +0x20
    Event::ChangeRecovery* m_recovery28;  // +0x28
    ChangeEvent* m_events30[4];        // +0x30: owns the four above
    LoadAreaChange* m_load50;          // +0x50
    int m_state58;                     // +0x58
    unsigned int m_flags5c;            // +0x5c: 4 = the loading screen is closing
    int m_waitIn60;                    // +0x60, frames (at most 60)
    int m_waitOut64;                   // +0x64, frames (at most 60)
    int m_effect68;                    // +0x68
    int m_target6c;                    // +0x6c: the area being changed to
};

}  // namespace Quest
}  // namespace Game
}  // namespace XG
