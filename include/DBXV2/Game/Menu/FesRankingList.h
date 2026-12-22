#pragma once
#include "XG/Heap.h"
#include "Game/Menu/SearchList.h"
#include <vector>

namespace XG { namespace Game { namespace Menu {

// GUESS: names. Avatar block of a downloaded festival ranking row.
struct FesRankingAvatar {
    FesRankingAvatar();  // 0x140735dc0
    unsigned char unknown00[0x92];
};

// GUESS: names. Player block of a ranking row; the same bytes appear as
// Agent::Client::NrtChoicePrefix in the network observer.
struct FesRankingPlayer {
    FesRankingPlayer(const FesRankingPlayer& other);             // 0x14071e740
    FesRankingPlayer& operator=(const FesRankingPlayer& other);  // 0x140721b60
    void GetAvatar(FesRankingAvatar* out) const;                 // 0x140723f20
    unsigned char unknown00[0x11];
    char name11[0xaf];
    __int64 unknownc0;
};
static_assert(sizeof(FesRankingPlayer) == 0xc8, "player block");

// GUESS: names. One player row of the individual festival ranking.
struct FesRankingEntry {
    FesRankingPlayer player;
    int valuec8;
    int text_idcc;
    int valued0;
    int valued4;
};
static_assert(sizeof(FesRankingEntry) == 0xd8, "individual row stride");
static_assert(offsetof(FesRankingEntry, valuec8) == 0xc8, "individual row value");

// GUESS: names. One team row of the team rankings.
struct FesTeamRankingEntry {
    int rank;
    int team;
    int value08;
    int unknown0c;
    int value10;
};
static_assert(sizeof(FesTeamRankingEntry) == 0x14, "team row stride");

// GUESS: names. Downloaded slice of the individual ranking; self_index is the
// ranking position of the player, or -1.
struct FesIndividualRanking {
    FesIndividualRanking() { Clear(); }
    void Clear() {
        entries.clear();
        total = 0;
        self_index = -1;
        value20 = 0;
        value28 = 0;
        first = -1;
    }
    std::vector<FesRankingEntry> entries;
    int total;
    int self_index;
    __int64 value20;
    __int64 value28;
    int first;
};
static_assert(sizeof(FesIndividualRanking) == 0x38, "individual slice");

// GUESS: names. Downloaded team ranking.
struct FesTeamRanking {
    FesTeamRanking() { Clear(); }
    void Clear() {
        is_final = 0;
        entries.clear();
        value20 = 0;
        value28 = 0;
        value30 = 0;
    }
    int is_final;
    std::vector<FesTeamRankingEntry> entries;
    __int64 value20;
    __int64 value28;
    int value30;
};
static_assert(sizeof(FesTeamRanking) == 0x38, "team ranking");

// GUESS: names. State of the shown ranking; the previous one is kept to
// restore it when the player has no row.
struct FesRankingResult {
    FesRankingResult() : valid(0), first(0), count(0), total(0), request(0), kind(0), reset(1) {}
    int valid;
    int first;
    int count;
    int total;
    int request;
    int kind;
    int reset;
    FesIndividualRanking individual;
    FesTeamRanking team;
};
static_assert(sizeof(FesRankingResult) == 0x90, "ranking state");

// GUESS: names. Festival state copied from the lobby control.
struct FesStateRecord {
    unsigned char unknown00[0x20];
    std::vector<int> values20;
    unsigned char unknown38[0x10];
    std::vector<__int64> values48;  // element type unknown, trivially destructible
    unsigned char unknown60[8];
    std::vector<int> values68;
    unsigned char unknown80[8];
};

struct FesStateHead {
    int value00;
    int value04;
    __int64 value08;
};

struct FesState {
    FesState() {
        value14 = 0;
        value18 = 0;
        value20 = 0;
        value28 = 0;
        Clear();
    }
    void Clear() {
        values30.clear();
        records48.clear();
        head.value00 = 0;
        head.value04 = value14;
        head.value08 = 0;
        value10 = 0;
    }
    FesStateHead head;
    int value10;
    int value14;
    __int64 value18;
    __int64 value20;
    __int64 value28;
    std::vector<int> values30;
    std::vector<FesStateRecord> records48;
};
static_assert(sizeof(FesState) == 0x60, "festival state");

// Universe Arts Festival rankings on top of the search list: the individual
// ranking (mode 0x12) is requested in windows, the team rankings (0x13, 0x14)
// at once. GUESS: member names.
class FesRankingList : public SearchList {
public:
    FesRankingList(int mode, const wchar_t* text3a0, const wchar_t* text3c0, int kind, int event,
                   int part, int team);
    ~FesRankingList() override {}
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void Clear() override;
    void Refresh() override;
    void OnEvent(int kind, int value) override;
    void SetHeader(int type, int mode, int value, int filter, int order, int kind, int page,
                   int row) override;
    void SetRows(int top) override;
    void UpdateResult() override;
    virtual void vf33();

private:
    enum State { kIdle, kOpenWait, kRequest, kReceive, kFailed };

    void UpdateItems(SearchItemManager* items, int top, int first, const FesIndividualRanking* ranking);
    static void UpdateTeamItems(SearchItemManager* items, int team, const FesTeamRanking* ranking);
    int FindSelfRow();
    int GetSelfIndex();
    int IsSelfAt(int index);
    int HasProfileAt(int index);
    void UpdateRanking(float elapsed);

    std::wstring m_text3a0;
    std::wstring m_text3c0;
    int m_event3e0;
    int m_part3e4;
    int m_team3e8;
    FesState m_fes_state3f0;
    int m_state450;
    float m_timer454;
    int m_keep_rows458;
    int m_request_top45c;
    int m_request_num460;
    int m_request464;
    int m_kind468;
    FesRankingResult m_result470;
    FesRankingResult m_previous500;
    int m_self_missing590;
    int m_value594;
};
static_assert(sizeof(FesRankingList) == 0x598, "festival ranking list extent");
}}}
