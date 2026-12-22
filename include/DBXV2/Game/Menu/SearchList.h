#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/ButtonGuide.h"
#include "Game/Menu/MatchingDialog.h"
#include "Game/Menu/FesReceptionState.h"
#include "Game/Menu/SearchItemManager.h"
#include "Game/Common/OggyLibraryBase.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
struct SearchSourceDea40;

// Scrolling list of avatars or parties (SEARCH_LIST.iggy): search results,
// favorites, recent players, party members and, in derived classes, rankings.
// GUESS: method and member names. type is the caller's purpose (0 search ...),
// mode selects the titles and the row layout.
class SearchList : public OggyBaseSe {
public:
    SearchList(int type, int mode, int value, int capacity);  // 0x1405de400
    ~SearchList() override;                                   // 0x1405de7e0
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void vf13(const OggyEventPrefix* event) override;
    void vf14(const OggyEventPrefix* event) override;
    void vf15(const OggyEventPrefix* event) override;
    void vf17(const OggyEventPrefix* event) override;
    virtual void Clear();                                                      // [18]
    virtual void Refresh();                                                    // [19]
    virtual void OnEvent(int kind, int value);                                 // [20]
    virtual void SetHeader(int type, int mode, int value, int filter, int order, int kind,
                           int page, int row);                                 // [21]
    virtual void SetRows(int top);                                             // [22]
    virtual void SetPosition(int page, int row);                               // [23]
    virtual void SetValue10(int value);                                        // [24]
    virtual void OpenDialog(int message);                                      // [25]
    virtual void CloseDialog();                                                // [26]
    virtual void UpdateDialog(float elapsed);                                  // [27]
    virtual void DrawDialog(Eva::EmDrawContext* ctx);                          // [28]
    virtual void RequestResult();                                              // [29]
    virtual void UpdateResult();                                               // [30]
    virtual int GetDialogValue();                                              // [31]
    virtual int GetDialogMessage(int message);                                 // [32]

    int Add(const SearchSource1ce0* source);
    int Add(const SearchSource1ee0* source, unsigned __int64 leader_id);
    int Add(const SearchSource1fc0* source);
    int Add(const SearchSource2130* source);
    int Add(const SearchSource2200* source);
    int Add(const SearchSource22d0* source);
    int sub_1405dea40(const SearchSourceDea40* source);  // adds a recent player
    int sub_1405deda0();
    int GetSelectedValue68();
    unsigned __int64 GetSelectedId();
    int GetSelectedValue70();
    int sub_14029ae80();  // folded getter; GUESS: 0 = record, 1 and 2 = other ends of the member list
    void Close(int clear);
    void SetTitle(const wchar_t* title);
    void RegisterLibrary();
    int IsLibraryLoaded();
    int IsFes();
    void UpdateFesTextures();
    int ShowProfile(const SearchItem* item);

    static int IsRankingMode(int mode);
    static void SetScoreUnit(OggyBase* menu, const wchar_t* text);
    static void SetScoreUnit2(OggyBase* menu, const wchar_t* text);
    // The movie sends page and row packed into one number.
    static void SplitCursor(int value, int* page, int* row);

protected:
    int m_type1f0;
    int m_mode1f4;
    int m_value1f8;
    int m_filter1fc;
    int m_order200;
    int m_kind204;
    SearchItemManager* m_items208;
    int m_page210;
    int m_row214;
    int m_selected218;
    int m_selected_row21c;
    int m_refresh220;
    MatchingDialog* m_dialog228;
    int m_result_requested230;
    ButtonGuide* m_guide238;
    std::wstring m_title240;
    int m_top260;
    int m_opened264;
    int m_is_ttl268;
    int m_value26c;
    Common::OggyLibraryBase* m_library270;
    std::wstring m_fes_textures278[4];
    int m_has_fes2f8;
    FesReceptionState m_fes300;
};
static_assert(sizeof(SearchList) == 0x3a0, "list extent");
}}}
