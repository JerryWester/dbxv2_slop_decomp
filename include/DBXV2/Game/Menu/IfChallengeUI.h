#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include <string>
#include <vector>

namespace XG { namespace Game { namespace Menu {
// Movie with the list of the challenges of the breakers interface in the lobby:
// a title, two numbers and for each challenge its texts and the progress. RTTI
// names OggyBaseSe as the only parent. GUESS: method and member names.
class IfChallengeUI : public OggyBaseSe {
public:
    struct Item {  // 0x70 bytes
        std::wstring name00;
        std::wstring text20;
        int goal40;
        int progress44;
        int value48;                 // shown as it is, meaning unknown
        std::wstring progress_text50;  // made by vf09 from progress and goal
    };
    struct Data {  // 0x40 bytes
        std::wstring title00;
        std::vector<Item> items20;
        int value38;  // two numbers next to the title, meaning unknown
        int value3c;
    };

    explicit IfChallengeUI(const Data& data);          // 0x140536b60
    ~IfChallengeUI() override;                         // inlined in ??_G 0x140536cd0
    void vf09(float elapsed) override;                 // 0x140536f30
    void vf11(Eva::EmDrawContext* ctx) override {
        if (m_ui40 != nullptr) {
            OggyBase::vf11(ctx);
        }
    }
    void vf13(const OggyEventPrefix*) override {
        SetMenuFlagMask(2, 1);
        SetMenuFlagMask(1, 1);
    }
    void vf14(const OggyEventPrefix*) override {}
    void vf17(const OggyEventPrefix* event) override;  // 0x140536d50

    void Close();  // 0x140536ef0

private:
    Data m_data1f0;
};
static_assert(sizeof(IfChallengeUI::Item) == 0x70, "stride of the list");
static_assert(sizeof(IfChallengeUI) == 0x230, "end of the members");
}}}  // namespace XG::Game::Menu
