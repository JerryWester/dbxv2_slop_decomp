#include "Game/Battle/QTEBtlHud.h"
#include "Game/Sprite/Sprite.h"
#include <algorithm>

namespace XG { namespace Game { namespace Battle {

// Helpers use the minimum element view below and the shared Sprite declaration.
// Original element lifetime, allocation, ownership and complete API stay unknown.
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

void sub_1401f2d00(void* action, int value) {
    QTEBtlTimerHudAction* timer = static_cast<QTEBtlTimerHudAction*>(action);
    for (unsigned int group = 0; group < 2; ++group) {
        void** element = timer->m_groups10[group];
        for (unsigned int i = 0; i < 4; ++i, ++element) {
            sub_1401f30c0(*element, value);
        }
    }
}

void sub_1401f3040(void* element, float elapsed) {
    if (element) {
        QTEBtlHudElementView* view = static_cast<QTEBtlHudElementView*>(element);
        view->m_float0c += elapsed * 60.0f;
    }
}

void sub_1401f3080(void* element, float value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float0c = value;
}

void sub_1401f3090(void* element, int value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float08 = static_cast<float>(value);
}

void sub_1401f30b0(void* element, float value) {
    if (element) static_cast<QTEBtlHudElementView*>(element)->m_float08 = value;
}

void sub_1401f30c0(void* element, int value) {
    if (element) {
        Sprite::Sprite* sprite = static_cast<QTEBtlHudElementView*>(element)->m_sprite00;
        if (sprite) sprite->SetVisible(value);
    }
}

}}}
