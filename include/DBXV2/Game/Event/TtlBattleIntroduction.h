#pragma once
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

struct MobVfxParam;

namespace XG {
namespace Game {
namespace Event {

// Opening of a figure battle (vtables 0x141128240 and 0x141128278): the camera
// shows the figures of the two teams one after the other. A button skips it.
// GUESS: the names of all states and members.
class TtlBattleIntroduction : public IPhase, public Common::Procedure::Single<TtlBattleIntroduction> {
public:
    enum { kTeamCount = 2 };

    static IPhase* Create(int mode);  // 0x1408ee580

    TtlBattleIntroduction();
    virtual ~TtlBattleIntroduction() {}
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();    // folded: 0x1400b9190
    virtual void Finish();
    virtual int GetNextPhase();  // folded: 0x140229440

private:
    // How far the phase is. The button works in all steps but NONE and LEAVE.
    enum Step { STEP_NONE, STEP_OPEN, STEP_FIRST_TEAM, STEP_SECOND_TEAM, STEP_LEAVE };

    void StateSetup();           // 0x1408ef790
    void StateResetMobs();       // 0x1408ef8d0
    void StateHoldMobs();        // 0x1408efa40
    void StatePlaceMobs();       // 0x1408efbf0
    void StateOpen();            // 0x1408ef440
    void StateWaitOpen();        // 0x1408f0360
    void ShowFirstTeam();        // 0x1408eeef0
    void StateFirstTeam();       // 0x1408f0150
    void StateFirstTeamEnd();    // 0x1408f0230
    void ShowSecondTeam();       // 0x1408efd70
    void StateSecondTeam();      // 0x1408f0040
    void StateSecondTeamEnd();   // 0x1408ef310
    void StateLeave();           // 0x1408eed90
    void StateLoad();            // 0x1408f02e0

    // Called by the actions of the fighters. GUESS: what the arguments are.
    static void OnTeamSound(float unk0, int unk1, int unk2, int unk3, int unk4, void* context);   // 0x1408ee7f0
    static void OnVoice(float unk0, int unk1, int unk2, int unk3, int unk4, void* context);  // 0x1408ee810
    // Called for every effect that is about to start.
    static void VfxCallback(MobVfxParam* param, int type, int id, int* flags, int value, int override_id,
                            void* context);  // 0x1408eecb0

    int m_finished;             // +0x50
    int m_posing[kTeamCount];   // +0x54 the first figure has not finished its pose
    int m_voices[kTeamCount];   // +0x5c cue of the first figure, -1 for none
    int m_skipped;              // +0x64
    int m_step;                 // +0x68
    int m_loading;              // +0x6c the files of the battle were requested
};
static_assert(sizeof(TtlBattleIntroduction) == 0x70, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
