#include "Game/Battle/QTEBtlHud.h"
#include <algorithm>

namespace XG { namespace Game { namespace Battle {

// Caller footprints only. These helper bodies remain unread;
// the declarations supply no pointee, provider, ownership or unit contract.
void sub_1401f2d00(void* action, int value);
void sub_1401f3040(void* element, float elapsed);
void sub_1401f3080(void* element, float value);
void sub_1401f3090(void* element, int value);
void sub_1401f30b0(void* element, float value);
void sub_1401f30c0(void* element, int value);

QTEBtlHudActionBase::~QTEBtlHudActionBase() {}
QTEBtlCommandHudAction::~QTEBtlCommandHudAction() {}
QTEBtlGaugeHudAction::~QTEBtlGaugeHudAction() {}
QTEBtlTimerHudAction::~QTEBtlTimerHudAction() {}

void QTEBtlCommandHudAction::vf02(int value) {
    QTEBtlHudActionBase::vf02(value);
    sub_1401f30c0(m_primary10, value);
    sub_1401f30c0(m_secondary20, value);
}

void QTEBtlGaugeHudAction::vf02(int value) {
    QTEBtlHudActionBase::vf02(value);
    sub_1401f30c0(m_primary10, value);
    sub_1401f30c0(m_secondary18, value);
}

void QTEBtlTimerHudAction::vf02(int value) {
    QTEBtlHudActionBase::vf02(value);
    sub_1401f2d00(this, value);
    sub_1401f30c0(m_extra50, value);
}

void QTEBtlCommandHudAction::vf01(float elapsed) {
    if (vf04() && m_word28 != 0 && m_word2c != 0) {
        sub_1401f3040(m_secondary20, elapsed);
    }
}

void QTEBtlGaugeHudAction::vf01(float elapsed) {
    if (!vf04()) return;
    QTEBtlHudActionBase::vf01(elapsed);
    float value = std::min(m_value20 * 100.0f, 100.0f);
    sub_1401f3080(m_primary10, value);
    if (value >= 100.0f) {
        sub_1401f30c0(m_secondary18, 1);
        sub_1401f3040(m_secondary18, elapsed);
    }
}

void QTEBtlTimerHudAction::vf01(float elapsed) {
    if (!vf04()) return;
    QTEBtlHudActionBase::vf01(elapsed);
    int previous = m_group60;
    if (previous != 1 && !(m_value58 > m_threshold5c)) {
        void** group = m_groups10[previous];
        for (unsigned int i = 0; i < 4; ++i, ++group) sub_1401f30c0(*group, 0);
        m_group60 = 1;
        group = m_groups10[1];
        for (unsigned int i = 0; i < 4; ++i, ++group) sub_1401f30c0(*group, 1);
        if (m_extra50) sub_1401f30b0(m_extra50, 1.0f);
    }
    int value = static_cast<int>(m_value58 * 100.0f);
    int divisor = 1;
    for (int i = 3; i >= 0; --i) {
        sub_1401f3090(m_groups10[m_group60][i], (value / divisor) % 10);
        divisor *= 10;
    }
}

}}}
