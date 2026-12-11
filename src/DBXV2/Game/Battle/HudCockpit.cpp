#include "Game/Battle/HudCockpit.h"

namespace XG {
namespace Game {
namespace Battle {

extern "C" void sub_1401c7c20(HudSub_16* manager);
extern "C" void sub_1401c7cb0(HudSub_16* manager);
extern "C" void sub_1401bb350(HudCockpit* self, HudSub_18* sub);

HudCockpit::~HudCockpit() {
    Finalize();
    XG::Afx::IFramework::GetInstance()->vf03(this);
}

int HudCockpit::vf11() {
    m_sub_1b160.vf04();
    sub_1401c7c20(&m_sub_1b0e0);
    m_sub_1b160.vf03();
    sub_1401c7cb0(&m_sub_1b0e0);
    m_unk1b480 = 0;
    sub_1401bb350(this, &m_sub_1b488);
    m_unk1b484 = 1;
    return 0;
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
