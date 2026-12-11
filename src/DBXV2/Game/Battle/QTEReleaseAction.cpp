#include "XG/Heap.h"
#include "Game/Battle/QTEReleaseAction.h"

namespace XG { namespace Game { namespace Battle {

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
