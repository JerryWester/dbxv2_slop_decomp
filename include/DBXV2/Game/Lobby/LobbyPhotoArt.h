#pragma once
#include "Game/Lobby/CameraManager.h"
#include "Job/Helper.h"
#include "XG/Timer.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}

namespace Game {
namespace Menu {
class OggyBaseSe;
class PopupPause;
}

namespace Lobby {

// GUESS: that it is one part; the constructor clears it as a whole.
struct LobbyPhotoUnk120 {
    int m_unk00[9];
};

// XG::Game::Lobby::LobbyPhotoArt, vtable 0x14108c230. The photo mode of the
// lobby. Partial: what reaches the stored photos, the account or the session is
// not reviewed. GUESS: the names of the methods and members.
class LobbyPhotoArt : public CSingleton<LobbyPhotoArt>, public Job::Helper {
public:
    // The steps of the mode, as far as the small questions show them.
    enum Step { STEP_NONE = -1, STEP_READY = 2, STEP_RUN = 3, STEP_4 = 4 };

    LobbyPhotoArt();            // 0x14040d0a0
    virtual ~LobbyPhotoArt();   // deleting 0x14040d210, not reviewed
    int sub_1402b53c0();        // 0x1402b53c0 (folded) +0x20 GUESS: whether the menu is open

    void Draw(Eva::EmDrawContext* context);  // 0x14040d280 the menus over the picture
    int IsLoading();                         // 0x14040da20 up to step 1
    int sub_14040da40();                     // 0x14040da40 from step 3 on
    int IsStep4();                           // 0x14040da60
    int IsReady();                           // 0x14040da80 at step 2
    int HasDialog();                         // 0x14040daa0
    void ClosePause();                       // 0x14040dcf0
    void SetUnk40(int value);                // 0x14040dd40
    void SetUnk180(int value);               // 0x14040dd50 only at step 2
    static void ShowCharas();                // 0x14040ebe0 takes a flag from all characters

private:
    void* m_unk20;
    void* m_unk28;
    void* m_unk30;
    void* m_unk38;
    int m_unk40;
    void* m_unk48;                   // the mode runs while it is set
    void* m_unk50;
    void* m_unk58;
    void* m_unk60;
    void* m_unk68;
    unsigned __int64 m_unk70[2];
    void* m_unk80;
    void* m_unk88;
    void* m_unk90;
    Menu::OggyBaseSe* m_menu98;
    Menu::PopupPause* m_pausea0;
    Menu::OggyBaseSe* m_dialoga8;
    unsigned char m_padb0[0x70];
    LobbyPhotoUnk120 m_unk120;
    int m_step144;
    int m_state148;                  // 2 and 3: the menu at +0x98 is in front
    Timer m_timer150;
    unsigned char m_pad178[4];
    int m_unk17c;
    int m_unk180;
};
static_assert(sizeof(LobbyPhotoArt) == 0x188, "LobbyPhotoArt size");

}  // namespace Lobby
}  // namespace Game
}  // namespace XG
