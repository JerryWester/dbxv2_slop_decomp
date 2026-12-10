#include "XG/Heap.h"
#include "Game/Menu/LoginBonus.h"
#include "Game/Menu/OggyBaseSe.h"

namespace XG {
namespace Game {
namespace Menu {

// GUESS: names; only game-side call contracts are represented here.
void sub_14066d620(OggyBase* self, const char* name, int flags);
int sub_14066d5a0(OggyBase* self);
int sub_14066d580(OggyBase* self);
void sub_14066d830(OggyBase* self, int mask, int enabled);

// Opaque allocation view for the externally implemented dialog constructor.
// Its 0x3a0 allocation is observed at this caller, not full field recovery.
class CmnDialog : public OggyBaseSe {
public:
    CmnDialog();
private:
    unsigned char m_unknown230[0x170];
};
static_assert(sizeof(CmnDialog) == 0x3a0, "observed dialog allocation");

LoginBonus::LoginBonus(const LoginBonusParameters& parameters)
    : OggyBase(0, 0), m_parameters(parameters),
      m_primary(nullptr), m_secondary(nullptr), m_text(nullptr) {
    sub_14066d620(this, "data/msg/login_bonus_text", 1);
    vf05();
    m_text = XG_NEW LoginBonusTextState(32, 4, 1.0f, 0);
}

LoginBonus::~LoginBonus() {
    if (m_primary != nullptr) {
        delete m_primary;
        m_primary = nullptr;
    }
    if (m_secondary != nullptr) {
        delete m_secondary;
        m_secondary = nullptr;
    }
    if (m_text != nullptr) {
        delete m_text;
        m_text = nullptr;
    }
}

void LoginBonus::vf11(Eva::EmDrawContext* context) {
    if (m_primary != nullptr) m_primary->vf11(context);
    if (m_secondary != nullptr) m_secondary->vf11(context);
}

void LoginBonus::vf09(float elapsed) {
    if (sub_14066d5a0(this)) return;
    if (m_primary == nullptr) {
        if (!OggyBase::vf07()) return;
        m_primary = XG_NEW CmnDialog;
        if (m_primary == nullptr) return;
        sub_14057e000();
    }
    if (m_secondary != nullptr) {
        if (!m_secondary->vf07()) return;
        if (sub_14066d5a0(m_secondary)) {
            sub_14066d830(this, 4, sub_14066d580(m_primary));
            sub_14066d830(this, 1, 1);
        }
        m_secondary->vf09(elapsed);
    } else {
        if (!m_primary->vf07()) return;
        if (sub_14066d5a0(m_primary)) {
            if (!sub_14057de30()) return;
            sub_14066d830(this, 4, sub_14066d580(m_primary));
            sub_14066d830(this, 1, 1);
        } else {
            m_primary->vf09(elapsed);
        }
    }
}
}  // namespace Menu
}  // namespace Game
}  // namespace XG
