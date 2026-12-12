#pragma once
#include "Game/Menu/CmnDialog.h"
#include <string>

namespace XG { namespace Game { namespace Menu {
class StpDialog;

// Dialog with the legal notice for purchased currency. RTTI names CmnDialog as
// the only direct base. Owners allocate 0x3d0 bytes. The notice is downloaded
// from the store service while a StpDialog shows the progress or an error.
// GUESS: method and member names.
class LawDialog : public CmnDialog {
public:
    LawDialog();                                  // 0x140556a10
    ~LawDialog() override;                        // inlined in ??_G 0x140556ae0
    void vf09(float elapsed) override;            // 0x140556c50
    void vf11(Eva::EmDrawContext* ctx) override;  // 0x140556b90

    void Close();                                 // 0x140556c20
    void Start(int type);                         // 0x140556c30

private:
    enum State {
        kStateIdle,
        kStateBegin,    // connect to the store service
        kStateRequest,  // wait for the notice text
        kStateShow,     // the notice is open
        kStateError,    // the error message is open
        kStateEnd,
    };

    int IsServiceReady(int type);
    int RequestText(int type);
    int IsTextReceived(int type);
    const wchar_t* ReceiveText(int type);
    void EndService(int type);                    // 0x1405570e0
    void OpenMessage(int index);                  // 0x140557120

    int m_type;           // +0x3a0, only type 1 uses the store service
    int m_state;          // +0x3a4
    StpDialog* m_dialog;  // +0x3a8
    std::wstring m_text;  // +0x3b0
};
static_assert(sizeof(LawDialog) == 0x3d0, "observed dialog allocation");
}}}  // namespace XG::Game::Menu
