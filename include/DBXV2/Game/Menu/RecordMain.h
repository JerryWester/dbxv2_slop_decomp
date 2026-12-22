#pragma once
#include "Game/Battle/CharacterFileTable.h"
#include "Game/Menu/FlowBase.h"
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Menu/SearchItemManager.h"
#include <string>
#include <vector>

namespace XG { namespace Game {
namespace Lobby { struct LobbyCharaEntry; }
namespace Menu {
class ButtonGuide;
class CmnDialog;
class RecordEmblem;
class RecordEmotion;
class RecordMaster;
class RecordStats;
class RecordStatus;
class RecordTenkaichi;
class RecordTop;
class RecordXvs;
class TTLRecordDuel;
class TTLRecordStats;

// Record screen of one player (data/msg/record_text). It requests the record
// of the player, builds one menu object per page and moves between the pages;
// the current step is a pointer to a member function. GUESS: method, member
// and argument names. Members that are named by their address are not
// implemented: they use the save data or the services of the account.
class RecordMain : public OggyBaseSe, public Agent::Client::ISearchListener {
public:
    typedef void (RecordMain::*State)();

    RecordMain(int is_own, unsigned __int64 target_id, int target_type, int value4, int value5, int value6,
               int value7, int value8);  // 0x1405ba790
    ~RecordMain() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;

    void vf00(const RecordPlayerInfo* player, int is_found) override;
    void vf01(const std::vector<SearchSource2130>& found) override {}
    void vf02(const std::vector<SearchSource2200>& found) override {}
    void vf03(const std::vector<SearchSource22d0>& found) override {}
    void vf04(const void* result) override {}
    void vf05(const std::vector<SearchSource1ce0>& found) override;
    void vf06(int is_done) override;
    void vf07(const void* result) override {}

    int GetResult();      // 0x140554da0
    int sub_14029c0d0();  // folded getter
    // Shows a record that did not come from a search.
    void SetPlayer(const RecordPlayerInfo* player, int is_found);

private:
    // Rows of the dialog table.
    enum DialogId {
        kDialogRequestFailed = 0,
        kDialogWait = 1,
        kDialogLoading = 2,
        kDialogNoRecord = 3,
        kDialogAskAddFavorite = 4,
        kDialogAdded = 5,
        kDialogAddFailed = 6,
        kDialogFavoritesFull = 7,
        kDialogAskRemoveFavorite = 8,
        kDialogRemoved = 9,
        kDialogRemoveFailed = 10,
        kDialogRefused = 11,
        kDialogDuelRefused = 12,
    };
    // Results of sub_1405bba70.
    enum Input {
        kInputNext = 1,
        kInputPrevious = 2,
        kInputClose = 3,
        kInputChoose = 4,
        kInputProfile = 6,
        kInputAddFavorite = 7,
        kInputRemoveFavorite = 8,
        kInputEmblem = 9,
        kInputRefused = 10,
        kInputEmotion = 11,
    };

    std::wstring GetDialogText(int id);
    int sub_1405bba70();  // reads the pad and the choices of the screen
    void OpenDialog(int id);
    int LoadFigure(const RecordPlayerInfo* player);
    void ReleaseFigure();
    void ClosePages();
    void sub_1405bc290(int target_type, int value210, const RecordPlayerInfo* player);
    int IsConnected();
    int ArePagesClosed();
    static void OnXvsValue(int first, int second, int third, int fourth, RecordMain* self);
    static void OnFigureMotion(int motion, RecordMain* self);
    void PlaySound(int kind);
    void RemoveListener();
    void UpdateButtonGuide();

    void StateRefused();
    void StateDuel();
    void StateOpenDuel();
    void StateWaitClosed();
    void StateClose();
    void sub_1405bcd80();
    void StateFinishChoice();
    void StateChoose();
    void StateWaitChosen();
    void StateTtlStats2();
    void StateOpenTtlStats2();
    void StateWaitFailed();
    void sub_1405bd440();
    void StateOpenEmblem();
    void sub_1405bd8c0();
    void StateTenkaichi();
    void StateOpenTenkaichi();
    void StateAskFavorite();
    void StateWaitDialog();
    void StateOpen();
    void StateLoad();
    void sub_1405bdfc0();
    void StateMaster();
    void StateOpenMaster();
    void StateRequest();
    void StateRequestFromHost();
    void sub_1405be430();
    void StateWaitRecord();
    void StateStats();
    void StateOpenStats();
    void StateTtlStats();
    void StateOpenTtlStats();
    void StateStats2();
    void StateOpenStats2();
    void StateTop();
    void StateOpenTop();
    void StateTop3();
    void StateOpenTop3();
    void StateTop2();
    void StateOpenTop2();
    void StateXvs();
    void StateOpenXvs();

    void SetState(const State& state) { m_state2f8 = state; }
    int IsState(const State& state) { return m_state2f8 == state; }
    void SetCanChoose(const int& value) { m_can_choose214 = value; }
    void AskAddFavorite(State page);
    void AskRemoveFavorite(State page);
    int RequestRecord();
    int RequestFavorites();
    int AddFavorite(SearchSource1ce0 favorite);
    int RemoveFavorite(SearchSource1ce0 favorite);
    int ToggleFavorite(SearchSource1ce0 favorite, int is_favorite);

    int m_is_own1f8;
    int m_value1fc;
    int m_is_favorite200;
    int m_value204;
    int m_is_favorites_full208;
    int m_has_first_reply20c;  // the second reply opens the screen
    int m_value210;
    int m_can_choose214;
    int m_value218;
    short m_values21c[2];
    int m_values220[3];
    int m_values22c[3];
    int m_values238[2];
    int m_fade_scene240;  // restored by the destructor
    void* m_unknown248;
    unsigned __int64 m_target_id250;
    int m_target_type258;
    SearchItemAccount m_account25c;
    int m_choice2f4;
    State m_state2f8;
    State m_state308;  // step after a favorite dialog
    State m_state318;  // step after a message
    Lobby::LobbyCharaEntry* m_chara328;
    int m_figure330;  // -1 = none
    unsigned char m_unknown334[4];
    short m_values338[2];
    int m_dialog33c;
    OggyBase* m_page340;
    RecordStatus* m_status348;
    RecordTop* m_top350;
    RecordStats* m_stats358;
    RecordTenkaichi* m_tenkaichi360;
    RecordMaster* m_master368;
    RecordEmblem* m_emblem370;
    RecordEmotion* m_emotion378;
    TTLRecordStats* m_ttl_stats380;
    RecordXvs* m_xvs388;
    TTLRecordDuel* m_duel390;
    CmnDialog* m_dialog398;
    ButtonGuide* m_guide3a0;
    SearchSource1ce0* m_favorite3a8;
    int m_duel_amount3b0;
    int m_duel_flag3b4;
    int m_duel_flag3b8;
    int m_value3bc;
    int m_is_updated3c0;
    Battle::CharacterFileTable m_files3c8;
    // GUESS: tail of a 16-byte aligned object (see OggyBase in EditList.h).
    unsigned char m_unknown3e8[8];
};
static_assert(sizeof(RecordMain) == 0x3f0, "record screen allocation");
}}}
