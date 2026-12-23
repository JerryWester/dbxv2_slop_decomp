#include "XG/Heap.h"
#include "Game/Battle/TtlHudCommand.h"

#include "Game/Menu/ButtonGuide.h"

namespace XG {
namespace Game {
namespace Battle {

const int TtlHudCommand::s_guides[] = {1, 189, 193, 192, 78};

TtlHudCommand::TtlHudCommand() : m_guide08(nullptr), m_index10(-1), m_is_shown14(0) {
    m_guide08 = new (nullptr, -1, nullptr) Menu::ButtonGuide();
    m_guide08->SetGuide(0, 0, 0);
}

TtlHudCommand::~TtlHudCommand() {
    if (m_guide08 != nullptr) {
        delete m_guide08;
        m_guide08 = nullptr;
    }
}

void TtlHudCommand::Draw(Eva::EmDrawContext* context) {
    if (m_guide08 != nullptr && !m_guide08->IsSuspended()) m_guide08->vf11(context);
}

void TtlHudCommand::Clear() {
    if (m_guide08 != nullptr) {
        m_guide08->SetGuide(0, 0, 0);
        m_is_shown14 = 0;
    }
}

void TtlHudCommand::Reset() {
    if (m_guide08 != nullptr) m_guide08->SetGuide(0, 0, 0);
    m_is_shown14 = 0;
    m_index10 = -1;
}

void TtlHudCommand::Show() {
    if (m_index10 != -1) Set(m_index10);
}

void TtlHudCommand::Set(int guide) {
    if (m_guide08 != nullptr) {
        m_guide08->SetGuide(s_guides[guide], 0, 0);
        m_index10 = guide;
        m_is_shown14 = 1;
    }
}

}  // namespace Battle
}  // namespace Game
}  // namespace XG
