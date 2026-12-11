#include "Game/Battle/HudCockpit.h"
#include <string.h>

namespace XG {
namespace Game {
namespace Battle {

extern "C" void sub_1401c7c20(HudSub_16* manager);
extern "C" void sub_1401c7cb0(HudSub_16* manager);
extern "C" void sub_1401bb350(HudCockpit* self, HudSub_18* sub);

HudCockpit::HudCockpit()
    : m_chara_files(0x168),
      m_unk19a80(nullptr),
      m_unk1b0d8(1),
      m_sub_1b160(2),
      m_unk1b480(0),
      m_pos1ea60(Eva::EmMathConst::vZero),
      m_unk1f210(0) {
    memset(m_blockb28, 0, sizeof(m_blockb28));
    memset(m_block028, 0, sizeof(m_block028));
    memset(m_block1a8, 0, sizeof(m_block1a8));
    memset(m_unk1ba58, 0, sizeof(m_unk1ba58));
    for (int i = 0; i < 16; ++i) {
        for (int j = 0; j < 8; ++j) m_limits23640[i].m_v[j] = -1;
    }
    Setup();
    XG::Afx::IFramework::GetInstance()->vf02(this);
}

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
