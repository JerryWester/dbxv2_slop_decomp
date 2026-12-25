#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/OsqDetailUI.h"
#include "Game/Menu/OsqViewParam.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
class ButtonGuide;

// Shows one offline story quest before it is started: a page with the quest and a page with
// the lines of its story. Owned by OnlineScenario together with the archive. RTTI names
// Single<OsqDetail> as the only parent. Partial: the states that read the save data or the
// quest tables are only declared. GUESS: all names.
class OsqDetail : public Common::Procedure::Single<OsqDetail> {
public:
    OsqDetail();                          // 0x140636ba0
    ~OsqDetail() override;                // 0x140636cb0, ??_G 0x140636dd0

    void Load();                          // 0x140637230
    void Unload();                        // 0x140637290
    // param is copied; quest is an index into the sorted story quests.
    void Open(const OsqViewParam& param, int quest, float y, int uses_guide);  // 0x1406384a0
    void Draw(Eva::EmDrawContext* ctx);   // 0x140637180
    int GetQuestNumber();                 // 0x140638920, the index when the quest is not found
    // Folded; GUESS: names after the use in OnlineScenario.
    int IsDecided();                      // 0x1400b9190
    int IsHidden();                       // 0x1402df4a0, m_is_hidden54

private:
    enum { kTabCount = 2 };
    struct Line {
        std::wstring text;
        int flag;
    };

    void UpdateLines();                   // 0x140636ec0
    void UpdateTab();                     // 0x1406370a0

    void StateFinish();                   // 0x140637380, hides everything
    void StateEnd();                      // 0x140637640
    void StateDetailEnd();                // 0x140637ff0
    void sub_1406373e0();                 // external states
    void sub_140637710();
    void sub_140637f20();

    int m_is_requested48;                 // set by Load
    int m_unknown4c;
    int m_unknown50;
    int m_is_hidden54;
    OsqViewParam m_param58;
    int m_quest1380;
    OsqDetailUI m_ui1390;
    float m_y1670;
    int m_uses_guide1674;
    ButtonGuide* m_guide1678;             // owned
    unsigned int m_tab1680;
    int m_unknown1684;
    unsigned int m_scroll1688;            // first line that is shown
    std::vector<Line> m_lines1690;
    OggyBase* m_menu16a8;                 // the three menus are owned
    long long m_unknown16b0;
    OggyBase* m_menu16b8;
    int m_unknown16c0;
    OggyBase* m_menu16c8;
};
static_assert(sizeof(OsqDetail) == 0x16d0, "OsqDetail");
}}}  // namespace XG::Game::Menu
