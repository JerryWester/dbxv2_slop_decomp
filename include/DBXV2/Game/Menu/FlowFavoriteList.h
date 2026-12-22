#pragma once
#include "Game/Menu/FlowBase.h"
#include "Game/Menu/SearchList.h"

namespace XG { namespace Game { namespace Menu {

// Flow of the favorite list: requests the favorite players, lists them and
// opens the record screen of the selected one. GUESS: method and member names.
class FlowFavoriteList : public FlowBase {
public:
    FlowFavoriteList();
    ~FlowFavoriteList() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void Start() override;         // folded: FlowAvatarSearch 0x14052cbe0
    void UpdateRecord() override;
    void CloseRecord() override;
    virtual void OpenList();       // [27]
    virtual void ResumeList();     // [28]
    virtual void StartSearch();    // [29]
    virtual void UpdateList();     // [30]

    void vf05(const std::vector<SearchSource1ce0>& found) override;

private:
    int BeginSearch();

    unsigned char m_unknown218[8];
    SearchList* m_list220;
    int m_keep_list228;  // GUESS: zero = the list is requested again after the record screen
};
}}}
