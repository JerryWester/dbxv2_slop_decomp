#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Job/Helper.h"
#include <string>
#include <vector>

namespace XG { namespace Eva { class EmDrawContext; }}

namespace XG { namespace Game { namespace Menu {
class PopupRuleUI;

// Popup with the rules of a battle: opens the movie, waits for a decision or
// for cancel and closes it again. RTTI names Single<PopupRule> and, at +0x48,
// Job::Helper as the parents; vtable 0x1410c31a8. GUESS: method and member
// names.
class PopupRule : public Common::Procedure::Single<PopupRule>, public Job::Helper {
public:
    struct Entry {  // 0x40 bytes
        std::wstring first00;
        std::wstring second20;
    };

    PopupRule(const std::wstring& title, const std::vector<Entry>& entries);  // 0x14058d4f0
    ~PopupRule() override;                                                    // inlined in ??_G 0x14058d870

    void Update();                          // 0x14058dc90
    void Draw(Eva::EmDrawContext* context);  // 0x14058d930

private:
    void StateLoad();   // 0x14058d950
    void StateStart();  // 0x14058dc10
    void StateInput();  // 0x14058db90
    void StateEnd();    // 0x14058dae0

    void DeleteUi();

    std::wstring m_title60;
    std::vector<Entry> m_entries80;
    int m_is_finished98;
    int m_is_decided9c;  // 0 after cancel
    PopupRuleUI* m_uia0;
};
static_assert(sizeof(PopupRule) == 0xa8, "end of the members");
}}}  // namespace XG::Game::Menu
