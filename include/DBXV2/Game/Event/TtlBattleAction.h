#pragma once
#include <deque>
#include "Eva/EmMath.h"
#include "Game/Battle/TtlBattleAICombo.h"
#include "Game/Common/ScrFade.h"
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

struct MobVfxParam;

namespace XG {
namespace Game {
namespace Event {

// The fight in a turn of the figure battles (vtables 0x141127ac8 and
// 0x141127b00): the attacker plays a combo against the target, may add a
// pursuit after a row of buttons, and then the other side attacks. Between the
// steps the actions that the skills of the figures trigger are played. The
// whole phase can be skipped; then every state runs on at once.
// GUESS: the names of all states and members.
class TtlBattleAction : public IPhase, public Common::Procedure::Single<TtlBattleAction> {
public:
    static IPhase* Create(int mode);  // 0x1408e24e0
    static void LoadFile();           // 0x1408e2d00
    static void ReleaseFile();        // 0x1408e93a0

    TtlBattleAction();  // 0x1408e1730
    virtual ~TtlBattleAction();
    virtual void Start();
    virtual void Update();
    virtual int IsFinished();  // folded: 0x1400b9190
    virtual void Finish();
    virtual int GetNextPhase();

private:
    enum { kButtonCount = 5 };
    // How the phase is skipped.
    enum Skip { SKIP_NONE, SKIP_POSSIBLE, SKIP_2, SKIP_FADE, SKIP_RUN };
    enum Pursuit { PURSUIT_NONE, PURSUIT_POSSIBLE, PURSUIT_FAILED, PURSUIT_DONE };
    // When the actions of the skills are played.
    enum Timing {
        TIMING_BEFORE = 3,
        TIMING_HIT = 4,
        TIMING_SPECIAL_HIT = 5,
        TIMING_ATTACK_END = 6,
        TIMING_AFTER = 7,
        TIMING_END = 9
    };

    // One of the two fighters.
    struct Side {
        Side()
            : m_mob(nullptr),
              m_team(-1),
              m_index(-1),
              m_special(0),
              m_damage(0),
              m_knocked_out(0),
              m_drained(0),
              m_combo(0),
              m_unk24(0),
              m_hits(0),
              m_rate2c(1.0f),
              m_rate30(1.0f),
              m_rate34(1.0f),
              m_rate38(1.0f),
              m_rate3c(1.0f),
              m_pursuit(0),
              m_pursuit_kind(0),
              m_pursuit_count(0) {}

        Battle::Mob* m_mob;   // +0x00
        int m_team;           // +0x08
        int m_index;          // +0x0c index of the fighter
        int m_special;        // +0x10
        int m_damage;         // +0x14
        int m_knocked_out;    // +0x18
        int m_drained;        // +0x1c the target lost its health
        int m_combo;          // +0x20 number in the combo file
        int m_unk24;          // +0x24
        int m_hits;           // +0x28 hits of the combo, or hits taken
        float m_rate2c;       // +0x2c to +0x3c: factors of the fighter before the fight
        float m_rate30;       // +0x30
        float m_rate34;       // +0x34
        float m_rate38;       // +0x38
        float m_rate3c;       // +0x3c
        int m_pursuit;        // +0x40 Pursuit
        int m_pursuit_kind;   // +0x44 which row of buttons
        int m_pursuit_count;  // +0x48 buttons that were right
    };
    static_assert(sizeof(Side) == 0x50, "layout");

    static void OnVfxStart(MobVfxParam* param, int type, int id, int* flags, int value, int override_id,
                           void* context);  // 0x1408e9640

    void StateLoad();               // 0x1408e4250
    void StateBegin();              // 0x1408e65d0
    void StateAppear();             // 0x1408e6820
    void StateWaitAppear();         // 0x1408e6b10
    void StateWaitOther();          // 0x1408e7060
    void StateBefore();             // 0x1408e6d30
    void StateBeforeActions();      // 0x1408e6e30
    void StateAttack();             // 0x1408e6f40
    void StateWaitCombo();          // 0x1408e3690
    void StateWaitTarget();         // 0x1408e43b0
    void StateHitActions();         // 0x1408e4580
    void StateDamage();             // 0x1408e46a0, not written: reaches the save system
    void StateWaitAttack();         // 0x1408e4c00
    void StateWaitDamage();         // 0x1408e3800
    void StateAfterDamage();        // 0x1408e38e0
    void StateKnockOut();           // 0x1408e3bc0
    void StatePursuit();            // 0x1408e4f50
    void StateWaitPursuit();        // 0x1408e6260
    void StateOpenCommand();        // 0x1408e5080
    void StateWaitCommand();        // 0x1408e5210
    void StateCommand();            // 0x1408e52d0
    void StateCommandResult();      // 0x1408e55f0
    void StateCloseCommand();       // 0x1408e56a0
    void StateCommandSuccess();     // 0x1408e5780
    void StateSendPursuit();        // 0x1408e5840
    void StateWaitSent();           // 0x1408e5910
    void StateOtherPursuit();       // 0x1408e59a0
    void StateWaitOtherPursuit();   // 0x1408e5a50
    void StatePursuitDecided();     // 0x1408e5b10, not written: reaches the save system
    void StateBeginPursuit();       // 0x1408e5d00
    void StatePursuitAttack();      // 0x1408e5d90
    void StateWaitPursuitAttack();  // 0x1408e5fa0
    void StateWaitPursuitDamage();  // 0x1408e6130
    void StateAttackEnd();          // 0x1408e33f0
    void StateAttackEndActions();   // 0x1408e3570
    void StateAfter();              // 0x1408e70f0
    void StateAfterActions();       // 0x1408e7230
    void StateNext();               // 0x1408e7340
    void StateFadeToNext();         // 0x1408e62f0
    void StateResetFighters();      // 0x1408e6450
    void StateWaitNext();           // 0x1408e6580
    void StateFightEnd();           // 0x1408e7450
    void StateEndActions();         // 0x1408e7570
    void StateAnnounceEnd();        // 0x1408e42d0
    void StateWaitAnnounce();       // 0x1408e3c10
    void StateFadeOut();            // 0x1408e3ca0
    void StateReset();              // 0x1408e3e00
    void StateWaitReady();          // 0x1408e40b0
    void StateEnd();                // 0x1408e4150

    void PlayActions(int timing);                                         // 0x1408e1b90
    float GetAttackerDistance(Battle::Mob* mob, Battle::Mob* target, float distance);  // 0x1408e1cb0
    float GetTargetDistance(Battle::Mob* mob, float distance);            // 0x1408e1ec0
    int CanPursue(TtlFigure* target, TtlFigure* attacker);                // 0x1408e1f50
    void CollectActions(int timing);                                      // 0x1408e2220
    void SetSkippable(int skippable);                                     // 0x1408e2520
    void FinishAction(Side* attacker, Side* target);                      // 0x1408e25a0
    void PopAction();                                                     // 0x1408e27c0
    TtlEventAction* GetAction();                                          // 0x1408e2910
    void UpdateLastHit(Side* attacker, Side* target);                     // 0x1408e2980
    int UpdateAction(Side* attacker, Side* target, int timing);           // 0x1408e2bc0
    int HasAction();                                                      // 0x1408e2ca0
    int SendPursuit(int kind, int count);                                 // 0x1408e2d80
    int ReceivePursuit(int* kind, int* count);                            // 0x1408e2e80, not written
    int SendReady();                                                      // 0x1408e3090
    int ReceiveReady();                                                   // 0x1408e31f0, not written
    void Setup();                                                         // 0x1408e7690
    void SetRates(Side* side, int fill, float rate);                      // 0x1408e8040
    void Revive(Battle::Mob* mob);                                        // 0x1408e8190
    void SetRate3c(Side* side, int half);                                 // 0x1408e81d0
    void PlaceTeams(Side* attacker, Side* target);                        // 0x1408e8320
    void PlaceFighter(Battle::Mob* mob, int team, float distance, unsigned int row, float x, float y);  // 0x1408e8540
    void PlaceForPursuit(Side* attacker, Side* target);                   // 0x1408e8670
    void StartAction(Side* attacker, Side* target);                       // 0x1408e8ea0, not written: as StateDamage

    // The copies that retail expands in other functions of the class.
    __forceinline TtlEventAction* FindAction();
    __forceinline void RemoveAction();
    __forceinline int CanPlayAction();
    __forceinline void ApplySkippable(int skippable);
    __forceinline void ApplyRates(Side* side, int fill, float rate);
    __forceinline void ReviveMob(Battle::Mob* mob);

    int CanAttackerMove(Side* attacker, Side* target);
    int IsPursuitPossible(Side* attacker);

    // A state that follows at once while the phase is skipped.
    void Next(State state) {
        SetState(state);
        if (m_skip == SKIP_RUN) SingleBase::Update();
    }
    int IsSkipping() const { return m_skip == SKIP_FADE || m_skip == SKIP_RUN; }

    int m_finished;                               // +0x050
    int m_connected;                              // +0x054
    int m_damage_shown;                           // +0x058
    int m_shake;                                  // +0x05c the last hit is shown
    int m_shake_time;                             // +0x060
    int m_action_shown;                           // +0x064
    int m_timer;                                  // +0x068
    int m_last_team;                              // +0x06c team that attacked before
    Side m_attacker;                              // +0x070
    Side m_target;                                // +0x0c0
    Battle::TtlBattleAICombo m_combo;             // +0x110
    Eva::EmVector m_offset;                       // +0x150 of the stage
    TtlBattleLogic* m_logic;                      // +0x160
    TtlBattleSystem* m_system;                    // +0x168
    TtlBattleScene* m_scene;                      // +0x170
    Common::ScrFade* m_fade;                      // +0x178
    Battle::NdSyncUnitTTLReady m_ready;           // +0x180
    Battle::NdSyncUnitTTLPursuit m_pursuit;       // +0x208
    std::deque<TtlEventAction> m_first_actions;   // +0x280 those of kind 0
    std::deque<TtlEventAction> m_second_actions;  // +0x2a8 all others
    int m_unk2d0;                                 // +0x2d0
    float m_target_hp;                            // +0x2d4
    int m_skip;                                   // +0x2d8 Skip
    int m_skip_fast;                              // +0x2dc
};
static_assert(sizeof(TtlBattleAction) == 0x2e0, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
