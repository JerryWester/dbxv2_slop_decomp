#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudMiniGamePanel.h"
#include <algorithm>

namespace XG {
namespace Game {
namespace Battle {

void sub_14088a100(TtlBtlHudMiniGamePanel* self, int a, int b);

inline void TtlBtlHudMiniGamePanel::ReleasePanels() {
    m_unk10 = 0;
    for (auto& p : m_unk20) {
        if (p) {
            delete p;
            p = nullptr;
        }
    }
}

inline void TtlBtlHudMiniGamePanel::Reset() {
    ReleasePanels();
    m_unk14 = 0;
    m_unk68 = 0;
    m_unk6c = 0;
    m_unk70.clear();
    m_unka0 = 0;
    m_unka4 = 0;
    m_unkb0 = 0;
    m_unkb4 = 0;
    m_unkbc = 0;
    m_unkc0 = 0;
    m_unkb8 = 0;
    m_unka8 = 0;
    sub_14088a100(this, m_unk18, m_unkac);
    std::fill(m_unk50, m_unk50 + 6, -1);
}

TtlBtlHudMiniGamePanel::TtlBtlHudMiniGamePanel()
    : m_unk10(0),
      m_unk14(0),
      m_unk18(0),
      m_unk20(),
      m_unk50(),
      m_unk68(0),
      m_unk6c(0),
      m_unk70(),
      m_unk88(0),
      m_unk90(Eva::EmMathConst::vZero),
      m_unka0(0),
      m_unka4(0),
      m_unka8(0),
      m_unkac(0),
      m_unkb0(0),
      m_unkb4(0),
      m_unkb8(0),
      m_unkbc(0),
      m_unkc0(0) {
    std::fill(m_unk20, m_unk20 + 6, static_cast<TtlBtlHudMiniGameOwnedBase*>(nullptr));
    Reset();
}

TtlBtlHudMiniGamePanel::~TtlBtlHudMiniGamePanel() {
    ReleasePanels();
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
