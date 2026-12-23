#include "XG/Heap.h"
#include "Game/Battle/TtlHudFader.h"

namespace XG {
namespace Game {
namespace Battle {

namespace {
const float FADE_SPEED = 6.0f;  // a sixth of a second for the whole way
}

TtlHudFader::TtlHudFader() : m_state08(STATE_HIDDEN), m_alpha0c(0.0f) {}

TtlHudFader::~TtlHudFader() {}

void TtlHudFader::Reset() {
    m_state08 = STATE_HIDDEN;
    m_alpha0c = 0.0f;
}

void TtlHudFader::Update(float seconds) {
    switch (m_state08) {
        case STATE_HIDDEN:
            m_alpha0c = 0.0f;
            break;
        case STATE_FADE_IN:
            m_alpha0c += seconds * FADE_SPEED;
            if (m_alpha0c >= 1.0f) {
                m_alpha0c = 1.0f;
                m_state08 = STATE_SHOWN;
            }
            break;
        case STATE_SHOWN:
            m_alpha0c = 1.0f;
            break;
        case STATE_FADE_OUT:
            m_alpha0c -= seconds * FADE_SPEED;
            if (m_alpha0c <= 0.0f) {
                m_alpha0c = 0.0f;
                m_state08 = STATE_HIDDEN;
            }
            break;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
