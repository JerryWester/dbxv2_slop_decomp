#pragma once
#include "Game/Common/Procedure/Single.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
class PartnerCustomizeListSkill;

// Page with the eight skills of a partner (movie AVATAR). A slot opens the list
// of the skills that fit it. RTTI names the class and both parents; vtables
// 0x1410dd788 and 0x1410dd820. GUESS: method and member names.
class PartnerCustomizeSkill : public OggyBaseSe, public Common::Procedure::Single<PartnerCustomizeSkill> {
public:
    enum { kSlotCount = 8 };

    // skills: the number of the skill of each slot, written when one is chosen.
    PartnerCustomizeSkill(int value, void* borrowed, int* skills);  // 0x140650860
    ~PartnerCustomizeSkill() override;                              // inlined in ??_G 0x140650ae0
    void vf09(float elapsed) override;                 // 0x1406510b0
    void vf17(const OggyEventPrefix* event) override;  // 0x140650cc0

    static int GetKindIndex(int kind);  // 0x140650df0, -1 for unknown kinds
    static int GetSlotKind(int slot);   // 0x140650e60
    int GetListValue();                 // 0x140650eb0, 0 without a list
    void SetEnabled(int enabled);       // 0x140651070, also for the list

private:
    void StateIdle();      // folded: 0x14001f580
    void StateSelect();    // 0x140650ed0
    void StateOpenList();  // 0x140650fc0: not read
    void UpdateTexts();    // 0x1406511f0: not written

    PartnerCustomizeListSkill* m_list238;
    int m_value240;       // for the list
    void* m_borrowed248;  // for the list
    int m_slot250;        // slot of the open list, -1 for none
    int* m_skills258;
    std::wstring m_texts260[kSlotCount];
    LoginBonusTextState* m_text360;
    int m_keyboard_kind368;  // see KeyboardLayout::UpdateIcons
};
}}}  // namespace XG::Game::Menu
