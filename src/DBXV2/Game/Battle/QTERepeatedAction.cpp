#include "XG/Heap.h"
#include "Game/Battle/QTERepeatedAction.h"
#include <cstddef>

namespace XG { namespace Game { namespace Battle {
static_assert(offsetof(QTEActionParam, m_repeat30) == 0x30, "parameter record");
static_assert(offsetof(QTEActionParam, m_value40) == 0x40, "parameter record");

QTERepeatedAction::QTERepeatedAction(const QTERepeatedActionDesc& desc)
    : QTEInputActionBase(desc), m_count24(0) {
    m_required20 = desc.m_count18;
}

QTERepeatedActionDesc::QTERepeatedActionDesc(const QTEActionParam& param)
    : QTEInputActionDescBase(param), m_count18(param.m_repeat30) {
}

void QTERepeatedAction::vf03(float elapsed) {
    QTEInputActionBase::vf03(elapsed);
    if (CheckRepeat(-1)) {
        ++m_count24;
        if (m_count24 >= m_required20) {
            m_state10 = 1;
        }
        QTEBtlHud* hud = sub_1402306f0();
        if (hud) {
            hud->Pulse();
        }
    }
}

}}}  // namespace XG::Game::Battle
