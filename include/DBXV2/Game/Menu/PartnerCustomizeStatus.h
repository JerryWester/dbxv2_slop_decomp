#pragma once
#include "Game/Menu/OggyBaseSe.h"
#include "Game/Common/Procedure/Single.h"

namespace XG { namespace Game { namespace Menu {
struct LoginBonusTextState;
// Only the primary virtual-deletion interface is used in this scope.
class PartnerCustomizeStatusOwned {
public:
    virtual ~PartnerCustomizeStatusOwned();
};

// Required lifetime prefix. Concrete children, callback/state construction,
// full allocation/alignment and remaining menu behavior are unrecovered.
class PartnerCustomizeStatus
    : public OggyBaseSe,
      public Common::Procedure::Single<PartnerCustomizeStatus> {
public:
    PartnerCustomizeStatus(int value, void* borrowed, int option);
    ~PartnerCustomizeStatus() override;
    void vf09(float elapsed) override;
private:
    // GUESS: name. Initial procedure state; its body is the shared empty
    // function (identical-code-folded with Lobby::ICharaState::vf04).
    void StateIdle();

    PartnerCustomizeStatusOwned* m_child238;
    PartnerCustomizeStatusOwned* m_child240;
    PartnerCustomizeStatusOwned* m_child248;
    int m_value250;
    void* m_borrowed258;
    int m_value260;
    LoginBonusTextState* m_text268;
};
}}}  // namespace XG::Game::Menu
