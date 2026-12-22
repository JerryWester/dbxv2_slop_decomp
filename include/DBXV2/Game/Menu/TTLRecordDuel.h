#pragma once
#include "Game/Menu/OggyBaseSe.h"

namespace XG { namespace Game { namespace Menu {
class CmnGuideWindow;
class PopupPause;

// Two-choice popup of the records menu (data/msg/record_text) with a help
// text window. RTTI names Menu::OggyBaseSe as the only parent; RecordMain
// creates it and reads m_result once the menu is suspended. GUESS: method and
// member names.
class TTLRecordDuel : public OggyBaseSe {
public:
    // RecordMain leaves for another screen on the first two results.
    enum ResultType {
        kResultNone = -1,
        kResultFirst = 0,
        kResultSecond = 1,
        kResultFirstRefused = 2,
        kResultSecondRefused = 3,
        kResultCancelled = 4,
    };

    TTLRecordDuel();                                 // 0x1408c9a10
    ~TTLRecordDuel() override;                       // inlined in ??_G 0x1408c9ae0
    void vf09(float elapsed) override;               // 0x1408c9db0
    void vf11(Eva::EmDrawContext* ctx) override;     // 0x1408c9cb0

    int GetResult() const { return m_result; }
    int IsReady();                                   // 0x1408c9b70
    void RaisePopupSlot13();                         // 0x1408c9c90
    void Open(int amount, int second_allowed);       // 0x1408c9d40

private:
    const void* GetMessages();
    void RestartPopup();                             // 0x1408c9d00
    void ShowHelp(int choice);                       // 0x1408c9f50

    int m_result;             // +0x1f0
    PopupPause* m_popup;      // +0x1f8
    CmnGuideWindow* m_guide;  // +0x200: created by IsReady
    int m_selected_item;      // +0x208: last item the popup reported
    int m_amount;             // +0x20c: compared with the save's checked integer
    int m_second_allowed;     // +0x210
};
}}}  // namespace XG::Game::Menu
