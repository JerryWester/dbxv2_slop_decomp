#pragma once
#include "Game/Menu/SearchList.h"

namespace XG { namespace Game { namespace Menu {

// GUESS: names. Identity of the player a ranking is requested for.
struct RankingKey {
    RankingKey();                               // 0x14071c900
    explicit RankingKey(const void* source);    // 0x14071c8a0
    unsigned char unknown00[0x3c];
};

// GUESS: names. One downloaded slice of a ranking.
struct RankingResult {
    RankingResult() : valid(0), first(0), count(0), total(0), request(0), entries(nullptr) {}
    int valid;
    int first;
    int count;
    int total;
    int request;
    RankingEntry* entries;
};
static_assert(sizeof(RankingResult) == 0x20, "ranking slice");

// Download side of a ranking screen. RTTI names the class; the methods are
// external and their names are GUESSes from use.
class RankingBase : public OggyBase {
public:
    static int sub_14067d6d0(int order, int is_reverse);
    static int sub_14067d6e0(int order, int is_reverse);
    int IsFinished();   // 0x14067d6f0
    int HasFailed();    // 0x1401e57c0, folded getter
    void Request(int board, int param, int range, int top, int num);                 // 0x14067e9d0
    void Request(int board, const RankingKey* key, int range, int top, int num,
                 int value);                                                         // 0x14067ea80
    void GetResult(RankingEntry** entries, RankingResult* result);                   // 0x14067eb40
};

// Ranking screen on top of the search list: requests a window of rows around
// the cursor and copies the reply into the item store. GUESS: member names.
class RankingList : public SearchList {
public:
    RankingList(int mode, const void* key, const wchar_t* text400, const wchar_t* text420, int kind,
                int value, RankingBase* ranking, const wchar_t* text3e0, int request_value);
    RankingList(int mode, int key, const wchar_t* text400, const wchar_t* text420, int kind,
                int value, RankingBase* ranking, const wchar_t* text3e0);
    ~RankingList() override {}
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

    static void UpdateItems(SearchItemManager* items, const RankingResult* result);
    static int FindSelf(const RankingResult* result);
    void UpdateRanking(float elapsed);

    int m_value3a0;
    RankingKey m_key3a4;
    std::wstring m_text3e0;
    std::wstring m_text400;
    std::wstring m_text420;
    RankingBase* m_ranking440;
    int m_state448;
    float m_timer44c;
    int m_keep_rows450;
    int m_request_top454;
    int m_request_num458;
    int m_request45c;
    int m_range460;
    RankingResult m_result468;
    int m_reset488;
    int m_unknown48c;
    int m_request_value490;
    int m_update_total494;
    int m_total498;
};
static_assert(sizeof(RankingList) == 0x4a0, "ranking list extent");
}}}
