#include "XG/Heap.h"
#include "Game/Battle/TtlBtlHudResult.h"

namespace XG { namespace Game { namespace Battle {
TtlBtlHudResult::~TtlBtlHudResult() {
    if (m_childbe8 != nullptr) {
        delete m_childbe8;
        m_childbe8 = nullptr;
    }
    if (m_childbf8 != nullptr) {
        delete m_childbf8;
        m_childbf8 = nullptr;
    }
    if (m_childbf0 != nullptr) {
        delete m_childbf0;
        m_childbf0 = nullptr;
    }
    if (m_childc00 != nullptr) {
        delete m_childc00;
        m_childc00 = nullptr;
    }
    if (m_childc08 != nullptr) {
        delete m_childc08;
        m_childc08 = nullptr;
    }
    if (m_childc18 != nullptr) {
        delete m_childc18;
        m_childc18 = nullptr;
    }
    if (m_childc10 != nullptr) {
        delete m_childc10;
        m_childc10 = nullptr;
    }
    if (m_childc20 != nullptr) {
        delete m_childc20;
        m_childc20 = nullptr;
    }
    if (m_childc28 != nullptr) {
        delete m_childc28;
        m_childc28 = nullptr;
    }
}
}}}  // namespace XG::Game::Battle
