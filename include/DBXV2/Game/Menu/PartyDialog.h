#pragma once
#include "Game/Menu/CSZenyWindow.h"
#include "Game/Menu/CmnDialog.h"
#include "Game/Menu/DuelDialog.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
// GUESS: names. Battle rule and detail shown by the invitation message. The
// defaults are one past the last entry of each text table.
struct PartyMatchInfo {
    PartyMatchInfo() : unknown00(-1), rule(2), detail(0x1a) {}
    int unknown00;
    int rule;    // index of the MCH_CMN_09 texts
    int detail;  // index of the MCH_CMN_10 texts
};

// GUESS: names. Partner name and match shown by the dialog.
struct PartyDialogText {
    explicit PartyDialogText(const char* text) : name(text != nullptr ? text : "") {}
    std::string name;
    PartyMatchInfo match;
};

// Message box of the party and invitation flow. Some messages charge a fee that
// depends on a level difference and open the currency window as well. RTTI names
// Menu::OggyBase as the only parent; own virtuals are ??_G, vf09 and vf11.
// GUESS: method and member names.
class PartyDialog : public OggyBase {
public:
    // A nonnull source replaces name with the name of its record.
    PartyDialog(int message, const char* name, const PartyMatchInfo* match, DuelOpponent* source);  // 0x140589360
    PartyDialog(int message, const char* name, DuelOpponent* source);                               // 0x140589550
    ~PartyDialog() override;                      // inlined in ??_G 0x140589830
    void vf09(float elapsed) override;            // 0x140589aa0
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x1405898d0

    int CanClose();                  // 0x140589920
    int NeedsNoReply();              // 0x140589980
    int ChangeMessage(int message);  // 0x1405899c0
    void Cancel();                   // 0x140589a50

private:
    // States of vf09.
    enum State {
        kStateLoad = 0,
        kStateOpening = 1,
        kStateShown = 2,
        kStatePayment = 3,
        kStateClosingZeny = 4,
        kStateNoMoney = 5,
        kStateDone = 6,
    };

    const wchar_t* GetMessageText(int fee);  // 0x140589ea0
    int UsesName();                          // 0x140589f60
    void PlayMessageSound(int message);      // 0x140589fc0
    void Open(const char* name, int fee);    // 0x14058a030
    // No out-of-line copies exist.
    int HasFee();
    int IsWaitMessage();

    unsigned char m_unknown1d8[8];
    int m_message;           // +0x1e0, index of the message tables
    CmnDialog* m_dialog;     // +0x1e8
    CSZenyWindow* m_zeny;    // +0x1f0
    PartyDialogText m_text;  // +0x1f8
    int m_fee;               // +0x228
    int m_state;             // +0x22c
    float m_time;            // +0x230
    float m_delay;           // +0x234, pending message change
    int m_has_packet;        // +0x238
    DuelPacket m_packet;     // +0x23c
};
}}}  // namespace XG::Game::Menu
