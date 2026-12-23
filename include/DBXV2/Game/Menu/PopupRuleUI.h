#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <cstdint>

namespace XG { class OggyDataValues; }

namespace XG { namespace Game { namespace Menu {
// Movie of the popup with the rules of a battle (POPUP_RULE.iggy). RTTI names
// OggyBaseSe as the only parent; vtable 0x1410c32e8. The methods call the
// function of the movie with the same name (table 0x1414bc8d0). GUESS: the
// other names and what the arguments mean.
class PopupRuleUI : public OggyBaseSe {
public:
    PopupRuleUI();                                    // 0x14058ddd0
    ~PopupRuleUI() override;                          // inlined in ??_G 0x14058de50
    void vf09(float elapsed) override;                // folded: 0x140462c80
    void vf11(Eva::EmDrawContext* context) override;  // folded: 0x140462950

    void Load();     // 0x14058dfb0
    int IsLoaded();  // folded: 0x1404e2e70
    void Create();   // 0x14058def0

    void Start();      // folded: 0x140462c40
    int IsStarted();   // 0x14058e120
    void End();        // folded: 0x140462c00
    int IsEnded();     // 0x14058e070
    void SetTitle(const wchar_t* title);                                        // 0x14058e350
    void SetContentCount(unsigned int count);                                   // 0x14058e2b0
    void SetContent(unsigned int index, const wchar_t* first, const wchar_t* second);  // 0x14058e1d0

private:
    enum Function { kStart, kIsStarted, kEnd, kIsEnded, kSetTitle, kSetContentCount, kSetContent, kFunctionNum };

    void ReleaseMovie();
    void Unload();
    void Call(int function);
    int CallBool(int function);
    void Call(int function, const OggyDataValues& arguments);

    int m_is_loading1f0;  // the files are requested
    std::uintptr_t m_members1f8[kFunctionNum];
};
static_assert(sizeof(PopupRuleUI) == 0x230, "end of the members");
}}}  // namespace XG::Game::Menu
