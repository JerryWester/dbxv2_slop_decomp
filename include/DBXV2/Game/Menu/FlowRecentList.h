#pragma once
#include "Game/Menu/RecordMain.h"
#include "Game/Menu/SearchList.h"

namespace XG { namespace Game { namespace Menu {

// List of the players met recently; opens the record screen of the selected
// one. Unlike the other flows it derives from OggyBaseSe and fills the list in
// its constructor. GUESS: method and member names.
class FlowRecentList : public OggyBaseSe {
public:
    FlowRecentList();
    ~FlowRecentList() override;
    void vf09(float elapsed) override;
    void vf11(Eva::EmDrawContext* ctx) override;

private:
    SearchList* m_list1f0;
    int m_result1f8;
    RecordMain* m_record200;
    unsigned __int64 m_target_id208;  // player the record screen shows
    int m_target_type210;
};
}}}
