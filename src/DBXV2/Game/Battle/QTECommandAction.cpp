#include "XG/Heap.h"
#include "Game/Battle/QTECommandAction.h"

namespace XG { namespace Game { namespace Battle {

QTECommandAction::QTECommandAction(const QTECommandActionDesc& desc)
    : QTEInputActionBase(desc), m_started20(0) {
}

QTECommandActionDesc::QTECommandActionDesc(const QTEActionParam& param) : QTEInputActionDescBase(param) {
}

void QTECommandAction::vf03(float elapsed) {
    if (m_started20 == 0) {
        if (!CheckInput(-1)) {
            return;
        }
        m_started20 = 1;
    }
    QTEInputActionBase::vf03(elapsed);
    if (CheckRepeat(-1)) {
        m_state10 = 1;
    }
}

}}}  // namespace XG::Game::Battle
