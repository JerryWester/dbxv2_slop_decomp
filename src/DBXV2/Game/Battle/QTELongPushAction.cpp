#include "XG/Heap.h"
#include "Game/Battle/QTELongPushAction.h"

namespace XG { namespace Game { namespace Battle {

QTELongPushAction::QTELongPushAction(const QTELongPushActionDesc& desc)
    : QTEInputActionBase(desc), m_required20(0), m_held24(0) {
    m_required20 = desc.m_hold18;
}

QTELongPushActionDesc::QTELongPushActionDesc(const QTEActionParam& param)
    : QTEInputActionDescBase(param), m_hold18(param.m_hold34) {
}

QTETakeOverParamBase* QTELongPushAction::CreateTakeOverParam() {
    QTETakeOverLongPushParam* param = XG_NEW QTETakeOverLongPushParam;
    param->m_held08 = m_held24;
    return param;
}

int QTELongPushAction::vf08() {
    if (GetState() == 0 && m_required20 - m_held24 >= m_time08) {
        return 1;
    }
    return 0;
}

void QTELongPushAction::vf04(const QTETakeOverParamBase* param) {
    if (CanTakeOver(param)) {
        m_held24 = static_cast<const QTETakeOverLongPushParam*>(param)->m_held08;
    }
}

void QTELongPushAction::vf03(float elapsed) {
    QTEInputActionBase::vf03(elapsed);
    if (CheckHold(-1)) {
        m_held24 += elapsed;
        if (m_held24 >= m_required20) {
            m_state10 = 1;
        }
    } else {
        m_held24 = 0;
    }
    QTEBtlHud* hud = sub_1402306f0();
    if (hud) {
        hud->SetGauge((m_held24 < m_required20 ? m_held24 : m_required20) / m_required20);
    }
}

}}}  // namespace XG::Game::Battle
