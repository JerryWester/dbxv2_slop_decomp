#include "XG/Heap.h"
#include "Game/Battle/QTEActionBase.h"

namespace XG { namespace Game { namespace Battle {

QTEActionBase::QTEActionBase(const QTEActionDescBase& desc) : m_time08(desc.m_time08) {
}

QTEActionDescBase::QTEActionDescBase(const QTEActionParam& param) : m_time08(param.m_time40) {
}

QTETakeOverParamBase::QTETakeOverParamBase() {
}

inline QTEActionBase::~QTEActionBase() {
}

QTEActionDescBase::~QTEActionDescBase() {
}

QTETakeOverParamBase::~QTETakeOverParamBase() {
}

int QTEActionBase::IsType(int type) {
    return GetType() == type;
}

int QTEActionBase::IsTimeOver() {
    if (GetState() == 0 && m_time08 <= 0.0f) {
        return 1;
    }
    return 0;
}

int QTEActionBase::vf08() {
    return IsTimeOver();
}

// Identical-code folded into 0x14017aaf0 by the linker; no own address.
void QTEActionBase::SetTime(float time) {
    m_time08 = time;
}

int QTEActionBase::CanTakeOver(const QTETakeOverParamBase* param) {
    if (GetType() == 4 || !param) {
        return 0;
    }
    return param->GetType() == GetType();
}

}}}  // namespace XG::Game::Battle
