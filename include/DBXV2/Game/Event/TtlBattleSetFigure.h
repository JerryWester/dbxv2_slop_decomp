#pragma once
#include <deque>
#include <vector>
#include "Game/Event/TtlSingle.h"
#include "Game/Event/IPhase.h"
#include "Game/Event/TtlBattleCommon.h"

namespace XG {
namespace Game {
namespace Event {

// Picks the places of the figures that the computer moves (RTTI unknown).
class TtlPlacePicker {
public:
    struct Placement {
        int m_unk00[20];
        int m_mob;        // +0x50
        int m_unk54[6];
        int m_position;   // +0x6c
    };
    struct Result {
        enum { kCount = 3 };

        Placement m_placements[kCount];
    };

    TtlPlacePicker();                 // 0x14094f7f0
    const Result* Pick(int unk0);     // 0x14094f860

private:
    struct Entry {
        int m_unk000[95];
    };

    std::vector<Entry> m_entries;
    void* m_unk18[2];
};
static_assert(sizeof(TtlPlacePicker) == 0x28, "member layout");

// The part of a turn in which the players place their figures (vtables
// 0x141128a18 and 0x141128a50). A cursor moves over the places of the own team;
// a figure is picked up, carried and put down, and marks show which skills work
// from which place. Online, the places go to the other side. Then the skills
// that the setup triggers are shown and the actions of the turn's start played.
// GUESS: the names of all states and members.
class TtlBattleSetFigure : public IPhase,
                           public Common::Procedure::TtlSingle<TtlBattleSetFigure>,
                           public Job::Helper {
public:
    static IPhase* Create(int mode);  // 0x1408f7310

    TtlBattleSetFigure();  // 0x1408f6ae0
    virtual ~TtlBattleSetFigure();
    virtual void Start();
    virtual void Update();       // folded: 0x1408f5690
    virtual int IsFinished();    // folded: 0x14010f430
    virtual void Finish();
    virtual int GetNextPhase();  // folded: 0x14020c160

private:
    enum { kTeamCount = 2, kPositionCount = 6 };
    // What a mark of a skill shows; -1 for no mark.
    enum Mark { MARK_NONE = -1, MARK_OPEN = 0, MARK_ACTIVE = 1 };

    void StateSendReady();      // 0x1408f8ad0
    void StateWaitReady();      // 0x1408f8c60
    void StateBegin();          // 0x1408f9d10
    void StateSelect();         // 0x1408f90d0
    void StatePickedUp();       // 0x1408f9a20
    void StateWaitPickedUp();   // 0x1408fa180
    void StateMove();           // 0x1408f9480
    void StatePutDown();        // 0x1408f8290
    void StateWaitPutDown();    // 0x1408fa200
    void StateCard();           // 0x1408f7be0
    void StateConfirm();        // 0x1408f7920
    void StateTimeUp();         // 0x1408f9fd0
    void StateSendPlaces();     // 0x1408f86b0
    void StateWaitPlaces();     // 0x1408f8890
    void StateReceivePlaces();  // 0x1408f8530, not written: evaluates the data of the other side
    void StateSwitchTeam();     // 0x1408f74f0
    void StateWaitDecided();    // 0x1408f9ae0
    void StateHideHud();        // 0x1408f9bc0
    void StateWaitHud();        // 0x1408f7890
    void StateShowCombos();     // 0x1408f7da0
    void StateWaitCombos();     // 0x1408fa280
    void StateBeginActions();   // 0x1408f8fd0
    void StateFirstActions();   // 0x1408f8ea0
    void StateNextFirst();      // 0x1408f9060
    void StateNextSecond();     // 0x1408f77c0
    void StateSecondActions();  // 0x1408f7670
    void StateEnd();            // 0x1408fa2f0, not written: uses the net service

    void CheckTeam(int team);                 // 0x1408f7070
    void PlaceFigure(int mob, int place, const Eva::EmVector& offset);  // 0x1408f7470
    void End();                               // 0x1408f8200
    void CancelMove();                        // 0x1408fa480
    void ClearEdge();                         // 0x1408fa600
    int FindFigure(int place);                // 0x1408fa6e0
    int GetFigureAtCursor();                  // 0x1408fa760
    int IsOccupied(int place);                // 0x1408fa7f0
    int IsLocked(int place);                  // 0x1408fa880
    void PickUp();                            // 0x1408fa940
    void PlaceOtherTeam(int announce);        // 0x1408fac60
    void ShowCursor(int place);               // 0x1408faf10
    void Decide();                            // 0x1408fafe0
    void ShowCombo(int team, int position);   // 0x1408fb1d0
    void UpdateActive(int team, int sound);   // 0x1408fb3d0
    int MoveCursor(int anywhere);             // 0x1408fba40
    void UpdateMarks(int team);               // 0x1408fbb50
    void ShowSkills(int mob);                 // 0x1408fbfe0
    void ShowMarks(int team);                 // 0x1408fc1e0
    void UpdateMarksOf(int mob);              // 0x1408fc630

    int m_finished;                               // +0x068
    int m_team;                                   // +0x06c the team that places its figures
    int m_confirm_step;                           // +0x070
    int m_other_decided;                          // +0x074
    int m_active[kTeamCount][kPositionCount];     // +0x078 positions with a working skill
    int m_column_marks[kPositionCount];           // +0x0a8 Mark
    int m_row_marks[kPositionCount];              // +0x0c0 Mark
    int m_shown_mob;                              // +0x0d8 the figure whose skills are shown, or -1
    std::deque<TtlEventAction> m_first_actions;   // +0x0e0 those of kind 0
    std::deque<TtlEventAction> m_second_actions;  // +0x108 all others
    int m_from_place;                             // +0x130 where the carried figure came from, or -1
    TtlEventPlayer m_player;                      // +0x138
    TtlPlacePicker m_picker;                      // +0x1b8
    Battle::NdSyncUnitTTLReady m_ready;           // +0x1e0
    Battle::NdSyncUnitTTLFigurePlace m_places;    // +0x268
    int m_pick_explained;                         // +0x300
    int m_put_explained;                          // +0x304
};
static_assert(sizeof(TtlBattleSetFigure) == 0x308, "phase allocation");

}  // namespace Event
}  // namespace Game
}  // namespace XG
