#pragma once
#include "Game/Menu/FlowBase.h"
#include "Game/Menu/SearchList.h"
#include "Game/Menu/SearchSetting.h"

namespace XG { namespace Game { namespace Menu {

// Flow of the party search: condition menu, list of the found parties, record
// screen of the selected one. GUESS: method and member names.
class FlowPartySearch : public FlowBase {
public:
    FlowPartySearch();
    ~FlowPartySearch() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void Start() override;
    void CloseRecord() override;
    int IsAvailable() override;
    virtual void OpenSetting();    // [27]
    virtual void UpdateSetting();  // [28]
    virtual void OpenList();       // [29]
    virtual void ResumeList();     // [30]
    virtual void StartSearch();    // [31]
    virtual void UpdateList();     // [32]

    void vf03(const std::vector<SearchSource22d0>& found) override;

private:
    int BeginSearch();  // GUESS: always inlined

    unsigned char m_unknown218[8];
    SearchSetting* m_setting220;
    SearchList* m_list228;
    PartySearchParam m_param230;
};
}}}
