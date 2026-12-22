#pragma once
#include "Game/Menu/FlowBase.h"
#include "Game/Menu/SearchList.h"
#include "Game/Menu/SearchSetting.h"

namespace XG { namespace Game { namespace Menu {

// Flow of the avatar search: condition menu, list of the found avatars, record
// screen of the selected one. GUESS: method and member names.
class FlowAvatarSearch : public FlowBase {
public:
    FlowAvatarSearch();
    ~FlowAvatarSearch() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;
    void Start() override;
    void CloseRecord() override;
    virtual void OpenSetting();    // [27]
    virtual void UpdateSetting();  // [28]
    virtual void OpenList();       // [29]
    virtual void ResumeList();     // [30]
    virtual void StartSearch();    // [31]
    virtual void UpdateList();     // [32]

    void vf01(const std::vector<SearchSource2130>& found) override;
    void vf02(const std::vector<SearchSource2200>& found) override;

private:
    int BeginSearch();  // GUESS: always inlined

    unsigned char m_unknown218[8];
    SearchSetting* m_setting220;
    SearchList* m_list228;
    AvatarSearchParam m_param230;
};
}}}
