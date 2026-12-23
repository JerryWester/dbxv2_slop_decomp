#pragma once
#include "Game/Common/Message/File.h"
#include "Game/Common/Procedure/Single.h"

namespace XG {
namespace Eva {
class EmDrawContext;
}
namespace Game {
namespace Battle {
class CharacterFileHandle;
}
namespace Menu {

class Advertise;
class CmnDialog;

// Logo sequence at the start of the game (vtable 0x1410bf9d0): the logos, then
// the notice about automatic saving. GUESS: names of methods and members.
class Logo : public Common::Procedure::Single<Logo> {
public:
    Logo();           // 0x14057ee80
    virtual ~Logo();  // 0x14057ef70
    void Step();                          // 0x1404d2510, shared by several menus
    void Draw(Eva::EmDrawContext* context);  // 0x14057f120
    int GetFinished() const;              // ICF 0x1402b7240

private:
    void StateLoad();    // 0x14057f470
    void StateLogos();   // 0x14057f170
    void StateNotice();  // 0x14057f1f0
    void StateClose();   // 0x14057f3e0

    Battle::CharacterFileHandle* m_file48;  // +0x48: lobby_text_<language>.msg
    Common::Message::File m_message50;      // +0x50
    Advertise* m_logos60;                   // +0x60
    int m_isLogosDrawn68;                   // +0x68, for one frame
    CmnDialog* m_dialog70;                  // +0x70
    int m_isDialogDrawn78;                  // +0x78, for one frame
    int m_isFinished7c;                     // +0x7c
};
static_assert(sizeof(Logo) == 0x80, "logo menu inside its event phase");

}  // namespace Menu
}  // namespace Game
}  // namespace XG
