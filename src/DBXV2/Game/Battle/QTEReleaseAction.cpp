#include "XG/Heap.h"
#include "Game/Battle/QTEReleaseAction.h"

namespace XG { namespace Game { namespace Battle {

// GUESS: names. QTE battle HUD view; SetGauge forwards to +0x700.
class QTEBtlHud {
public:
    void SetGauge(float value);  // sub_1401f1a10
};
QTEBtlHud* sub_1402306f0();  // battle system (dat_1415681c0) +0x4a58, then +0x22dc0

QTEReleaseAction::QTEReleaseAction(const QTEReleaseActionDesc& desc) : QTEInputActionBase(desc) {
}

QTEReleaseActionDesc::QTEReleaseActionDesc(const QTEActionParam& param)
    : QTEInputActionDescBase(param), m_value18(0) {
}

void QTEReleaseAction::vf03(float elapsed) {
    QTEInputActionBase::vf03(elapsed);
    QTEBtlHud* hud = sub_1402306f0();
    if (hud) {
        hud->SetGauge(1.0f);
    }
    if (CheckInput(-1)) {
        m_state10 = 1;
    }
}

}}}  // namespace XG::Game::Battle
